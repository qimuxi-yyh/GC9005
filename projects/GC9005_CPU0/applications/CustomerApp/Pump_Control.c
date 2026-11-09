#include "Pump_Control.h"
#include "UserInterface.h"
#include "rtthread.h"


#include <stdint.h>
#include <stdio.h>


#define PUMP_RX_QUEUE_SIZE 16U
#define PUMP_RX_BATCH_SIZE 8U
#define PUMP_DEBUG 0


/* 编辑保护时长与 SET 保持缓冲时长（毫秒） */
#define UI_EDIT_TIMEOUT_MS  20000
#define UI_SET_HOLD_MS      500

typedef struct
{
    CanBus_t bus;
    CanFrame_t frame;
} PumpRxItem_t;

rt_align(RT_ALIGN_SIZE) static rt_uint8_t s_rx_pool[RT_MQ_BUF_SIZE(sizeof(PumpRxItem_t),
                                                                   PUMP_RX_QUEUE_SIZE)];
static struct rt_messagequeue s_rx_queue;
static rt_bool_t s_initialized;
static volatile uint32_t s_rx_drop_count;
static uint32_t s_reported_drop_count;
static rt_tick_t s_last_diag_tick;
static uint16_t s_gforce_sync;

/*==========================================================
 * 1. 数据结构抽象：业务数据与 6 组编辑保护状态机
 *==========================================================*/

/* 速度行参数结构 (行 0~3 对应 30, 60, 90, 120) */
typedef struct
{
    uint8_t speed;
    uint8_t fc;
    uint8_t fr;
    uint8_t rc;
    uint8_t rr;
} SpeedParam_t;

static SpeedParam_t s_speed_params[4];

/* 反馈与姿态参数 */
typedef struct
{
    uint8_t fc;
    uint8_t fr;
    uint8_t rc;
    uint8_t rr;
} ReplyParam_t;

typedef struct
{
    uint8_t pitch;
    uint8_t roll;
} PrParam_t;

static ReplyParam_t s_reply_param;
static PrParam_t    s_pr_param;

/* UI 编辑组枚举索引 */
enum
{
    UI_GRP_SPEED30 = 0,
    UI_GRP_SPEED60,
    UI_GRP_SPEED90,
    UI_GRP_SPEED120,
    UI_GRP_REPLY,
    UI_GRP_PR,
    UI_GRP_COUNT
};

/* 编辑保护状态机组结构体 */
typedef struct
{
    uint8_t   state;        /* 0: 空闲(可刷ECU); 1: 编辑中(保护15s); 2: SET保持(500ms) */
    uint8_t   received;     /* 1: 收到过有效 ECU 数据 */
    uint32_t  finish_reg;   /* 编辑完成最后写回的寄存器 ID */
    rt_tick_t state_time;   /* 进入当前状态的起始 tick */
    void (*refresh_func)(void); /* 对应的刷新回调函数 */
} UiEditGroup_t;

/* 前向声明刷新函数 */
static void Pump_RefreshSpeedRow(uint8_t row);
static void Pump_RefreshSpeed0(void) { Pump_RefreshSpeedRow(0); }
static void Pump_RefreshSpeed1(void) { Pump_RefreshSpeedRow(1); }
static void Pump_RefreshSpeed2(void) { Pump_RefreshSpeedRow(2); }
static void Pump_RefreshSpeed3(void) { Pump_RefreshSpeedRow(3); }
static void Pump_RefreshReply(void);
static void Pump_RefreshPr(void);

/* 静态配置 6 组编辑保护状态机 */
static UiEditGroup_t s_ui_groups[UI_GRP_COUNT] =
{
    /* 组别             状态  收到  完成写回Reg  起始Tick  刷新函数 */
    [UI_GRP_SPEED30]  = { 0,   0,   1204,        0,        Pump_RefreshSpeed0 },
    [UI_GRP_SPEED60]  = { 0,   0,   1214,        0,        Pump_RefreshSpeed1 },
    [UI_GRP_SPEED90]  = { 0,   0,   1224,        0,        Pump_RefreshSpeed2 },
    [UI_GRP_SPEED120] = { 0,   0,   1234,        0,        Pump_RefreshSpeed3 },
    [UI_GRP_REPLY]    = { 0,   0,   1243,        0,        Pump_RefreshReply  },
    [UI_GRP_PR]       = { 0,   0,   1251,        0,        Pump_RefreshPr     },
};

/*==========================================================
 * 2. 批量刷新界面（采用 set_values_to_num_regs 批量跨核发送）
 *==========================================================*/
static void Pump_RefreshSpeedRow(uint8_t row)
{
    if (row >= 4 || !s_ui_groups[row].received) return;
    uint32_t base = 1200 + row * 10;
    struct reg_type regs[5];
    regs[0].mID = base + 0; regs[0].mValue = s_speed_params[row].speed;
    regs[1].mID = base + 1; regs[1].mValue = s_speed_params[row].fc;
    regs[2].mID = base + 2; regs[2].mValue = s_speed_params[row].fr;
    regs[3].mID = base + 3; regs[3].mValue = s_speed_params[row].rc;
    regs[4].mID = base + 4; regs[4].mValue = s_speed_params[row].rr;
    /* 1 次跨核通信打包写入 5 个寄存器 */
    pUserInterface->set_values_to_num_regs(regs, 5);
}

static void Pump_RefreshReply(void)
{
    if (!s_ui_groups[UI_GRP_REPLY].received) return;
    struct reg_type regs[4];
    regs[0].mID = 1240; regs[0].mValue = s_reply_param.fc;
    regs[1].mID = 1241; regs[1].mValue = s_reply_param.fr;
    regs[2].mID = 1242; regs[2].mValue = s_reply_param.rc;
    regs[3].mID = 1243; regs[3].mValue = s_reply_param.rr;
    pUserInterface->set_values_to_num_regs(regs, 4);
}

static void Pump_RefreshPr(void)
{
    if (!s_ui_groups[UI_GRP_PR].received) return;
    struct reg_type regs[2];
    regs[0].mID = 1250; regs[0].mValue = s_pr_param.pitch;
    regs[1].mID = 1251; regs[1].mValue = s_pr_param.roll;
    pUserInterface->set_values_to_num_regs(regs, 2);
}

/*==========================================================
 * 3. UI 交互事件响应与超时保护轮询
 *==========================================================*/
/* UI 写入事件回调 */
void Pump_Control_HandleUiValue(uint32_t reg_id, uint32_t value)
{
    if (reg_id == UI_POPUP_REG || reg_id == UI_EDIT_ACTIVITY_REG)
    {
        int grp = -1;

        if (value >= 1U && value <= 4U)
            grp = (int)(value - 1U);
        else if (value == 7U)
            grp = UI_GRP_REPLY;
        else if (value == 8U)
            grp = UI_GRP_PR;

        if (grp < 0)
            return;

        UiEditGroup_t *g = &s_ui_groups[grp];

        if (reg_id == UI_EDIT_ACTIVITY_REG)
        {
            /* 每次改值都从当前时间重新计时。 */
            g->state = 1;
            g->state_time = rt_tick_get();
            return;
        }

        /* 分阶段接入：未接好改值通知的组先沿用开窗保护。 */
        if (grp != UI_GRP_REPLY && g->state == 0)
        {
            g->state = 1;
            g->state_time = rt_tick_get();
        }

        pUserInterface->set_value_to_num_reg(2, 2);
        return;
    }

    /* 收到 SET 最后一笔写回后，进入 500 ms 缓冲。 */
    for (int i = 0; i < UI_GRP_COUNT; i++)
    {
        if (s_ui_groups[i].finish_reg == reg_id)
        {
            s_ui_groups[i].state = 2;
            s_ui_groups[i].state_time = rt_tick_get();
            break;
        }
    }
}

/* 统一超时检查：原先 144 行精简至 20 行通用循环 */
static void Pump_SpeedUiCheckTimeout(void)
{
    rt_tick_t now = rt_tick_get();
    for (int i = 0; i < UI_GRP_COUNT; i++)
    {
        UiEditGroup_t *g = &s_ui_groups[i];
        /* 状态 1：编辑中，满 15 秒超时恢复显示 */
        if (g->state == 1)
        {
            if ((rt_tick_t)(now - g->state_time) >= rt_tick_from_millisecond(UI_EDIT_TIMEOUT_MS))
            {
                g->state = 0;
                if (g->refresh_func) g->refresh_func();
                //pUserInterface->set_value_to_num_reg(2, 1);/*回到第一页*/
                rt_kprintf("[UI-EDIT] grp=%d timeout\r\n", i);
            }
        }
        /* 状态 2：SET 后保持 500ms，时间到后恢复显示最新 ECU 值 */
        else if (g->state == 2)
        {
            if ((rt_tick_t)(now - g->state_time) >= rt_tick_from_millisecond(UI_SET_HOLD_MS))
            {
                g->state = 0;
                if (g->refresh_func) g->refresh_func();
            }
        }
    }
}

/* 行参数对应的 CAN ID 映射表（哪怕完全离散也无所谓） */
static const uint32_t c_speed_can_ids[4] = 
{
    0x600,  /* 第 1 行 (Speed30)  */
    0x601,  /* 第 2 行 (Speed60)  */
    0x602,  /* 第 3 行 (Speed90)  */
    0x603   /* 第 4 行 (Speed120) */
};

/* 2. 通用的匹配查找函数 */
static int Pump_GetSpeedRowByCanId(uint32_t can_id)
{
    for (int i = 0; i < 4; i++)
    {
        if (c_speed_can_ids[i] == can_id)
        {
            return i; /* 匹配到了，返回行号 0~3 */
        }
    }
    return -1; /* 不是这 4 个速度报文 */
}

/* 收到 ECU 报文：保存数据并视编辑状态决定是否刷新 */
static void Pump_SpeedUiOnRx(const CanFrame_t *frame)
{
    const uint8_t *data = frame->data;
    /* 查表匹配4个速度 */
    int row = Pump_GetSpeedRowByCanId(frame->id);
    if (row >= 0)
    {
        s_speed_params[row].speed = data[2];
        s_speed_params[row].fc    = data[3];
        s_speed_params[row].fr    = data[4];
        s_speed_params[row].rc    = data[5];
        s_speed_params[row].rr    = data[6];
        s_ui_groups[row].received = 1;
        if (s_ui_groups[row].state == 0)
        {
            Pump_RefreshSpeedRow((uint8_t)row);
        }
        return;
    }
    /* 0x76E 包含 反馈 与 姿态参数 */
    else if (frame->id == 0x76E)
    {
        s_reply_param.fc = data[0] *10;
        s_reply_param.fr = data[1] *10;
        s_reply_param.rc = data[2] *10;
        s_reply_param.rr = data[3] *10;
        s_ui_groups[UI_GRP_REPLY].received = 1;
        s_pr_param.pitch = data[4];
        s_pr_param.roll  = data[5];
        s_ui_groups[UI_GRP_PR].received = 1;
        if (s_ui_groups[UI_GRP_REPLY].state == 0) Pump_RefreshReply();
        if (s_ui_groups[UI_GRP_PR].state == 0)    Pump_RefreshPr();
    }
}

/*==========================================================
 * 4. 任务初始化与报文解析接收
 *==========================================================*/
rt_err_t Pump_Control_Init(void)
{
    if (s_initialized) return RT_EOK;
    if (rt_mq_init(&s_rx_queue, "pump_rx", s_rx_pool,
                   sizeof(PumpRxItem_t), sizeof(s_rx_pool),
                   RT_IPC_FLAG_FIFO) != RT_EOK)
    {
        return -RT_ERROR;
    }
    s_gforce_sync = 0U;
    s_rx_drop_count = 0U;
    s_reported_drop_count = 0U;
    s_last_diag_tick = rt_tick_get();
    s_initialized = RT_TRUE;
    rt_kprintf("[PUMP] init OK, bus=%u\r\n", (unsigned int)PUMP_CONTROL_BUS);
    return RT_EOK;
}

int Pump_Control_PostCanRx(CanBus_t bus, const CanFrame_t *frame)
{
    PumpRxItem_t item;
    if (!s_initialized || frame == RT_NULL) return -1;
    if (bus != PUMP_CONTROL_BUS || frame->is_extended || frame->is_remote || frame->is_fd)
    {
        return 0;
    }
    item.bus = bus;
    item.frame = *frame;
    if (rt_mq_send(&s_rx_queue, &item, sizeof(item)) != RT_EOK)
    {
        s_rx_drop_count++;
        return -1;
    }
    return 0;
}

/* 有符号 16 位小端数：
 * 限幅到 -120～120，再加 122。
 */
static uint32_t Pump_DecodeGforce(const uint8_t *data)
{
    int32_t value;

    value = (int32_t)((uint32_t)data[0] |
                      ((uint32_t)data[1] << 8));

    if (value >= 32768)
    {
        value -= 65536;
    }

    if (value > 102)
    {
        value = 102;
    }
    else if (value < -102)
    {
        value = -102;
    }

    return (uint32_t)(102 + value);
}

/* 在 UserTask 中解析并更新 UI。 */
static void Pump_ParseRx(const CanFrame_t *frame)
{
    const uint8_t *data = frame->data;
    switch (frame->id)
    {
    case 0x767:
    case 0x766:
    {
        /* 批量写入 8 个寄存器（1050~1057），仅发起 1 次跨核通信 */
        struct reg_type regs[8];
        for (int i = 0; i < 8; i++)
        {
            regs[i].mID = 1050 + i;
            regs[i].mValue = data[i];
        }
        pUserInterface->set_values_to_num_regs(regs, 8);
        break;
    }
    case 0x76A:
    {
        /* 批量写入 G-force 的 3 个寄存器 */
        struct reg_type regs[3];
        regs[0].mID = 1100; regs[0].mValue = Pump_DecodeGforce(&data[0]);
        regs[1].mID = 1101; regs[1].mValue = Pump_DecodeGforce(&data[2]);
        regs[2].mID = 1102; regs[2].mValue = ++s_gforce_sync;
        pUserInterface->set_values_to_num_regs(regs, 3);
        break;
    }
    case 0x76E:
        Pump_SpeedUiOnRx(frame);
        break;
    case 0x600:
    case 0x601:
    case 0x602:
    case 0x603:
        pUserInterface->set_value_to_num_reg(5001, data[1]);
        Pump_SpeedUiOnRx(frame);
        break;
    case 0x768:
    case 0x76D:
    default:
        break;
    }
}

void Pump_Control_Process(void)
{
    PumpRxItem_t item;
    rt_tick_t now;
    if (!s_initialized) return;
    /* 每轮最多解析 8 帧 */
    for (unsigned int i = 0U; i < PUMP_RX_BATCH_SIZE; i++)
    {
        if (rt_mq_recv(&s_rx_queue, &item, sizeof(item), 0) != (rt_ssize_t)sizeof(item))
        {
            break;
        }
        Pump_ParseRx(&item.frame);
    }
    /* 轮询 6 组编辑保护状态机 */
    Pump_SpeedUiCheckTimeout();
    now = rt_tick_get();
    /* 丢帧诊断统计 */
    if ((rt_tick_t)(now - s_last_diag_tick) >= rt_tick_from_millisecond(1000))
    {
        s_last_diag_tick = now;
        if (s_reported_drop_count != s_rx_drop_count)
        {
            s_reported_drop_count = s_rx_drop_count;
            rt_kprintf("[PUMP] RX queue drops=%lu\r\n", (unsigned long)s_reported_drop_count);
        }
    }
}