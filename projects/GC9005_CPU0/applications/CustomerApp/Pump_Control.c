#include "Pump_Control.h"
#include "UserInterface.h"

#include <stdio.h>

#define PUMP_RX_QUEUE_SIZE 16U
#define PUMP_RX_BATCH_SIZE 8U
#define PUMP_TX_PERIOD_MS 100
#define PUMP_UI_ALL_VALID 0x3FU
#define PUMP_DEBUG 1

typedef struct
{
    CanBus_t bus;
    CanFrame_t frame;
} PumpRxItem_t;

/* UI 写回的控制目标。
 * CAN 接收反馈不会覆盖这里。
 */
typedef struct
{
    uint8_t mode;
    uint8_t weight;

    uint8_t fl_c;
    uint8_t fr_c;
    uint8_t rr_c;
    uint8_t rl_c;

} PanelControl_t;

rt_align(RT_ALIGN_SIZE) static rt_uint8_t s_rx_pool[RT_MQ_BUF_SIZE(sizeof(PumpRxItem_t),
                                                                   PUMP_RX_QUEUE_SIZE)];

static struct rt_messagequeue s_rx_queue;
static rt_bool_t s_initialized;

static volatile uint32_t s_rx_drop_count;
static uint32_t s_reported_drop_count;
static rt_tick_t s_last_diag_tick;

static PanelControl_t s_control;
static uint8_t s_control_valid;
static rt_bool_t s_tx_pending;
static rt_tick_t s_last_tx_tick;

static uint16_t s_gforce_sync;

/* 在两个任务启动前调用一次。 */
rt_err_t Pump_Control_Init(void)
{
    rt_err_t result;

    if (s_initialized != 0U)
    {
        return RT_EOK;
    }

    result = rt_mq_init(&s_rx_queue,
                        "pump_rx",
                        s_rx_pool,
                        sizeof(PumpRxItem_t),
                        sizeof(s_rx_pool),
                        RT_IPC_FLAG_FIFO);

    if (result != RT_EOK)
    {
        return result;
    }

    rt_memset(&s_control, 0, sizeof(s_control));

    s_control_valid = 0U;
    s_tx_pending = RT_FALSE;
    s_gforce_sync = 0U;

    s_rx_drop_count = 0U;
    s_reported_drop_count = 0U;

    s_last_tx_tick = rt_tick_get();
    s_last_diag_tick = s_last_tx_tick;

    s_initialized = RT_TRUE;
    rt_kprintf("[PUMP] init OK, bus=%u\r\n",
               (unsigned int)PUMP_CONTROL_BUS);

    return RT_EOK;
}

/* CanTask 调用：筛选并复制报文，不操作 UI。 */
int Pump_Control_PostCanRx(CanBus_t bus, const CanFrame_t *frame)
{
    PumpRxItem_t item;

    if (!s_initialized || frame == RT_NULL)
    {
        return -1;
    }

    /* 指定总线、经典 CAN、标准数据帧、8 字节。 */
    if (bus != PUMP_CONTROL_BUS ||
        frame->is_extended ||
        frame->is_remote ||
        frame->is_fd ||
        frame->length != 8U)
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

    if (value > 120)
    {
        value = 120;
    }
    else if (value < -120)
    {
        value = -120;
    }

    return (uint32_t)(122 + value);
}

/* 在 UserTask 中解析并更新 UI。 */
static void Pump_ParseRx(const CanFrame_t *frame)
{
    const uint8_t *data = frame->data;

#if PUMP_DEBUG
    rt_kprintf(
        "[PUMP] RX id=0x%03lX "
        "data=%02X %02X %02X %02X %02X %02X %02X %02X\r\n",
        (unsigned long)frame->id,
        (unsigned int)data[0],
        (unsigned int)data[1],
        (unsigned int)data[2],
        (unsigned int)data[3],
        (unsigned int)data[4],
        (unsigned int)data[5],
        (unsigned int)data[6],
        (unsigned int)data[7]);
#endif

    switch (frame->id)
    {
    case 0x767:
        pUserInterface->set_value_to_num_reg(1050, data[0]);
        pUserInterface->set_value_to_num_reg(1051, data[1]);
        pUserInterface->set_value_to_num_reg(1052, data[2]);
        pUserInterface->set_value_to_num_reg(1053, data[3]);

        /* DATA[4..7] 为回弹反馈。
         * UI 编号确定后再补充显示映射。
         */
        pUserInterface->set_value_to_num_reg(1054, data[4]);
        pUserInterface->set_value_to_num_reg(1055, data[5]);
        pUserInterface->set_value_to_num_reg(1056, data[6]);
        pUserInterface->set_value_to_num_reg(1057, data[7]);

        break;
    case 0x76A:
        pUserInterface->set_value_to_num_reg(1100, Pump_DecodeGforce(&data[0]));

        pUserInterface->set_value_to_num_reg(1101, Pump_DecodeGforce(&data[2]));

        s_gforce_sync++;

        pUserInterface->set_value_to_num_reg(1102, s_gforce_sync);

        break;
    case 0x76E:
        pUserInterface->set_value_to_num_reg(1054, data[6] & 0x03);

        /* 同步允许时，更新模式和载重显示。 */
        if ((data[6] & 0xC0U) != 0U)
        {
            pUserInterface->set_value_to_num_reg(
                1056U, (data[6] >> 2) & 0x03U);

            pUserInterface->set_value_to_num_reg(
                1055U, (data[6] >> 4) & 0x03U);
        }
        break;
    default:
        break;
    }
}

/* 在 UserTask 的 UI 写回回调中更新控制目标。 */
void Pump_Control_HandleUiValue(uint32_t reg_id,
                                uint32_t value)
{
    uint8_t *target;
    uint8_t valid_bit;

    if (!s_initialized)
    {
        return;
    }

    switch (reg_id)
    {
    case 1056U:
        target = &s_control.mode;
        valid_bit = 0x01U;
        break;

    case 1055U:
        target = &s_control.weight;
        valid_bit = 0x02U;
        break;

    case 1066U:
        target = &s_control.fl_c;
        valid_bit = 0x04U;
        break;

    case 1067U:
        target = &s_control.fr_c;
        valid_bit = 0x08U;
        break;

    case 1068U:
        target = &s_control.rr_c;
        valid_bit = 0x10U;
        break;

    case 1069U:
        target = &s_control.rl_c;
        valid_bit = 0x20U;
        break;

    default:
        return;
    }

    if (value > 255U)
    {
        rt_kprintf(
            "[PUMP] UI value out of range: reg=%lu value=%lu\r\n",
            (unsigned long)reg_id,
            (unsigned long)value);
        return;
    }

    *target = (uint8_t)value;

    s_control_valid |= valid_bit;
    s_tx_pending = RT_TRUE;

#if PUMP_DEBUG
    rt_kprintf(
        "[PUMP] UI reg=%lu value=%lu valid=0x%02X\r\n",
        (unsigned long)reg_id,
        (unsigned long)value,
        (unsigned int)s_control_valid);
#endif
}

/* 使用缓存的 UI 控制目标组包。 */
static int Pump_SendControl(void)
{
    CanFrame_t frame = {0};

    frame.id = 0x166U;
    frame.length = 8U;

    /* 清零初始化已设置：
     * 标准帧、数据帧、经典 CAN、不切换速率。
     */
    frame.data[0] = s_control.mode;
    frame.data[1] = s_control.weight;

    /* 按本次联调约定暂置 0。 */
    frame.data[2] = 0U;
    frame.data[3] = 0U;

    frame.data[4] = s_control.fl_c;
    frame.data[5] = s_control.fr_c;
    frame.data[6] = s_control.rr_c;
    frame.data[7] = s_control.rl_c;

    return Can_Send(PUMP_CONTROL_BUS, &frame);
}

/* 由已有 UserTask 每轮调用。 */
void Pump_Control_Process(void)
{
    PumpRxItem_t item;
    rt_tick_t now;
    unsigned int i;

    if (!s_initialized)
    {
        return;
    }

    /* 每轮最多解析 8 帧，留出处理共享内存的时间。 */
    for (i = 0U; i < PUMP_RX_BATCH_SIZE; i++)
    {
        if (rt_mq_recv(&s_rx_queue,
                       &item,
                       sizeof(item),
                       0) != (rt_ssize_t)sizeof(item))
        {
            break;
        }

        Pump_ParseRx(&item.frame);
    }

    now = rt_tick_get();

    /* 六个 UI 初值收齐后才允许发送。
     * UI 修改后提前发送，否则按 100 ms 周期发送。
     */
    if (s_control_valid == PUMP_UI_ALL_VALID &&
        (s_tx_pending ||
         (rt_tick_t)(now - s_last_tx_tick) >=
             rt_tick_from_millisecond(PUMP_TX_PERIOD_MS)))
    {
        s_tx_pending = RT_FALSE;
        s_last_tx_tick = now;

        if (Pump_SendControl() != 0)
        {
            rt_kprintf(
                "[PUMP] TX enqueue failed, retry on next period\r\n");
        }
    }

    /* 每秒检查一次业务接收队列是否丢帧。 */
    if ((rt_tick_t)(now - s_last_diag_tick) >=
        rt_tick_from_millisecond(1000))
    {
        s_last_diag_tick = now;

        if (s_reported_drop_count != s_rx_drop_count)
        {
            s_reported_drop_count = s_rx_drop_count;

            rt_kprintf("[PUMP] RX queue drops=%lu\r\n",
                       (unsigned long)s_reported_drop_count);
        }
    }
}