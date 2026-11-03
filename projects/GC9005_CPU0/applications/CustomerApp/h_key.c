#include "h_key.h"
#include "board.h"
#include "gc90xx_hal_conf.h"


/*==================================================================
 * 1. 矩阵键盘与时间参数配置
 *==================================================================*/
#define KEY_ROW_NUM                 3       /* 3 行 */
#define KEY_COL_NUM                 5       /* 5 列 */
#define KEY_TOTAL_NUM               (KEY_ROW_NUM * KEY_COL_NUM) /* 15 个按键 */

/* 0：临时停用第4、5列，PB4/PB5留给UART1；保留原有按键编号。 */
#define KEY_COL45_ENABLE            0

/* 扫描周期：每 5ms 扫描一次 */
#define KEY_SCAN_PERIOD_MS          5

/* 软件消抖：连续 3 次扫描电平一致确认有效 (3 * 5ms = 15ms) */
#define KEY_DEBOUNCE_TICKS          3

/* 长按判定：按住持续达到 1000ms 触发 (1000ms / 5ms = 200 ticks) */
#define KEY_LONG_TICKS              200

/* 连发起始延迟：长按触发后等待 200ms 开始连发 (200ms / 5ms = 40 ticks) */
#define KEY_REPEAT_START_TICKS      40

/* 连发周期：每隔 200ms 产生一次连发事件 (200ms / 5ms = 40 ticks) */
#define KEY_REPEAT_PERIOD_TICKS     40


#define KEY_MSG_QUEUE_SIZE          16



/*==================================================
 * 1. GPIO定义
 * 按你的实际硬件修改
 * 例子：
 * 行：PB11 PA10 PB10
 * 列：PB1 PB2 PB3 PB4 PB5
 *==================================================*/


/*-------------------- 行输出 --------------------*/
#define KEY_R1_PORT     GPIOB
#define KEY_R1_PIN      GPIO_PIN_11

#define KEY_R2_PORT     GPIOB
#define KEY_R2_PIN      GPIO_PIN_12

#define KEY_R3_PORT     GPIOB
#define KEY_R3_PIN      GPIO_PIN_13

/*-------------------- 列输入 --------------------*/
#define KEY_C1_PORT     GPIOB
#define KEY_C1_PIN      GPIO_PIN_1

#define KEY_C2_PORT     GPIOB
#define KEY_C2_PIN      GPIO_PIN_2

#define KEY_C3_PORT     GPIOB
#define KEY_C3_PIN      GPIO_PIN_3

#define KEY_C4_PORT     GPIOB
#define KEY_C4_PIN      GPIO_PIN_4

#define KEY_C5_PORT     GPIOB
#define KEY_C5_PIN      GPIO_PIN_5


/*==================================================================
 * 2. 扫描任务配置与状态数据
 *==================================================================*/
#define KEY_THREAD_STACK_SIZE   1024
#define KEY_THREAD_PRIORITY     4
#define KEY_THREAD_TIMESLICE    5

/* 静态分配扫描线程的栈与控制块（防止动态内存碎片） */
rt_align(RT_ALIGN_SIZE) static rt_uint8_t s_key_thread_stack[KEY_THREAD_STACK_SIZE];
static struct rt_thread s_key_thread;

/*==================================================================
 * 5. 按键独立状态机数据结构
 *==================================================================*/
typedef struct
{
    uint8_t  stable_level;      /* 当前认可的稳定电平：0=松开，1=按下 */
    uint8_t  last_raw;          /* 上一次采样的原始值 */
    uint8_t  debounce_cnt;      /* 连续相同采样次数计数器 */
    uint16_t press_ticks;       /* 按下持续时间计数器 (1 tick = 5ms) */
    uint8_t  long_reported;     /* 长按事件是否已经触发上报标志 (防止重复上报) */
    uint16_t repeat_start_cnt;  /* 连发启动延迟计数器 */
    uint16_t repeat_period_cnt; /* 连发周期计数器 */
} KeyState_t;

static KeyState_t s_key_state[KEY_TOTAL_NUM];



/* 存放当前这一轮扫描出来的 15 个按键电平：1 = 导通按下，0 = 断开松开 */
static uint8_t s_key_raw[KEY_TOTAL_NUM];


/*按键消息队列*/
static KeyMsg_t g_key_queue[KEY_MSG_QUEUE_SIZE];
static uint8_t g_q_write = 0;
static uint8_t g_q_read = 0;
static uint8_t g_q_count = 0;

/* 用于调试观察队列是否发生过溢出。 */
static volatile uint32_t g_q_drop_count = 0;

static void Key_DelaySmall(void)
{
    volatile uint8_t i;
    for(i = 0; i < 20; i++)
    {
        __NOP();
    }
}


static void Key_SetAllRowsHigh(void)
{
    HAL_GPIO_WritePin(KEY_R1_PORT, KEY_R1_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(KEY_R2_PORT, KEY_R2_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(KEY_R3_PORT, KEY_R3_PIN, GPIO_PIN_SET);
}


static void Key_SetRowLow(uint8_t row)
{
    switch(row)
    {
        case 0:
            HAL_GPIO_WritePin(KEY_R1_PORT, KEY_R1_PIN, GPIO_PIN_RESET);
            break;
        case 1:
            HAL_GPIO_WritePin(KEY_R2_PORT, KEY_R2_PIN, GPIO_PIN_RESET);
            break;
        case 2:
            HAL_GPIO_WritePin(KEY_R3_PORT, KEY_R3_PIN, GPIO_PIN_RESET);
            break;
        default:
            break;
    }
}


static uint8_t Key_ReadCol(uint8_t col)
{
    GPIO_PinState state = GPIO_PIN_SET;
    switch(col)
    {
        case 0:
            state = HAL_GPIO_ReadPin(KEY_C1_PORT, KEY_C1_PIN);
            break;
        case 1:
            state = HAL_GPIO_ReadPin(KEY_C2_PORT, KEY_C2_PIN);
            break;
        case 2:
            state = HAL_GPIO_ReadPin(KEY_C3_PORT, KEY_C3_PIN);
            break;
#if KEY_COL45_ENABLE
        case 3:
            state = HAL_GPIO_ReadPin(KEY_C4_PORT, KEY_C4_PIN);
            break;
        case 4:
            state = HAL_GPIO_ReadPin(KEY_C5_PORT, KEY_C5_PIN);
            break;
#endif
        default:
            break;
    }

    return (state == GPIO_PIN_RESET) ? 1 : 0;
}

/*==================================================================
 * 4. 硬件初始化与完整矩阵扫描
 *==================================================================*/
static void Key_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    /* 1. 初始化 3 根行线为推挽输出模式 */
    GPIO_InitStruct.Pin = KEY_R1_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(KEY_R1_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = KEY_R2_PIN;

    HAL_GPIO_Init(KEY_R2_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = KEY_R3_PIN;

    HAL_GPIO_Init(KEY_R3_PORT, &GPIO_InitStruct);

    /* 2. 只初始化已启用的列，避免占用UART1的PB4/PB5。 */
    GPIO_InitStruct.Pin = KEY_C1_PIN | KEY_C2_PIN | KEY_C3_PIN;
#if KEY_COL45_ENABLE
    GPIO_InitStruct.Pin |= KEY_C4_PIN | KEY_C5_PIN;
#endif
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    /* 3. 初始状态把所有行拉高 */
    Key_SetAllRowsHigh();
}

/*按键消息入队*/
static uint8_t Key_PushMsg(uint8_t key_id, KeyEvent_t event)
{
    rt_base_t level;

    level = rt_hw_interrupt_disable();

    if(g_q_count >= KEY_MSG_QUEUE_SIZE)
    {
        g_q_drop_count++;

        rt_hw_interrupt_enable(level);
        return 0;
    }
    g_key_queue[g_q_write].key_id = key_id;
    g_key_queue[g_q_write].event = event;

    g_q_write ++;

    if(g_q_write >= KEY_MSG_QUEUE_SIZE)
    {
        g_q_write  =0;
    }

    g_q_count++;

    rt_hw_interrupt_enable(level);
    return 1;
}

/*按键消息出队*/
uint8_t Key_GetMsg(KeyMsg_t *msg)
{
    rt_base_t level;

    if(msg == 0)
    {
        return 0;
    }

    level = rt_hw_interrupt_disable();

    if(g_q_count ==0)
    {
        rt_hw_interrupt_enable(level);
        return 0;
    }

    *msg = g_key_queue[g_q_read];
    g_q_read++;
    if(g_q_read >= KEY_MSG_QUEUE_SIZE)
    {
        g_q_read = 0;
    }

    g_q_count--;

    rt_hw_interrupt_enable(level);
    return 1;
}


static void Key_ScanMatrixRaw(void)
{
    uint8_t row, col;
    uint8_t index = 0;
    for(row = 0; row < KEY_ROW_NUM; row++)
    {
        /* 1. 先把所有行拉高，确保没有旧电平干扰 */
        Key_SetAllRowsHigh();

        /* 2. 只把当前要查的这行拉低 (点名) */
        Key_SetRowLow(row);

        /* 3. 稍微等待电平稳定 */
        Key_DelaySmall();

        /* 4. 保留5列编号，禁用的列固定返回未按下。 */
        for(col = 0; col < KEY_COL_NUM; col++)
        {
            s_key_raw[index] = Key_ReadCol(col);
            index++;
        }
    }
    /* 5. 扫描结束，恢复所有行的高电平 */
    Key_SetAllRowsHigh();
}




/*==================================================================
 * 5. 单键状态机流转核心算法
 *==================================================================*/
static void Key_UpdateOneKey(uint8_t key_id, uint8_t raw_pressed)
{
    KeyState_t *ks = &s_key_state[key_id];
    /* -------------------- 阶段一：消抖滤波 -------------------- */
    if (raw_pressed == ks->last_raw)
    {
        if (ks->debounce_cnt < KEY_DEBOUNCE_TICKS)
        {
            ks->debounce_cnt++;
        }
    }
    else
    {
        ks->last_raw = raw_pressed;
        ks->debounce_cnt = 0;
    }
    if (ks->debounce_cnt < KEY_DEBOUNCE_TICKS)
    {
        return;
    }
    /* -------------------- 阶段二：边沿跳变检测 (按下 / 抬起) -------------------- */
    if (raw_pressed != ks->stable_level)
    {
        ks->stable_level = raw_pressed;
        if (raw_pressed == 1)   /* 0 -> 1 刚稳定按下 */
        {
            ks->press_ticks       = 0;
            ks->long_reported     = 0;
            ks->repeat_start_cnt  = 0;
            ks->repeat_period_cnt = 0;
            Key_PushMsg(key_id, KEY_EVENT_DOWN);
        }
        else                    /* 1 -> 0 刚稳定松开 */
        {
            Key_PushMsg(key_id, KEY_EVENT_UP);
            /* 松手时若未达到长按阈值，触发短按 */
            if (ks->long_reported == 0)
            {
                Key_PushMsg(key_id, KEY_EVENT_SHORT);
            }
            ks->press_ticks       = 0;
            ks->long_reported     = 0;
            ks->repeat_start_cnt  = 0;
            ks->repeat_period_cnt = 0;
        }
        return;
    }
    /* -------------------- 阶段三：持续按下处理 (长按与连发) -------------------- */
    if (ks->stable_level == 1)
    {
        if (ks->press_ticks < 0xFFFF)
        {
            ks->press_ticks++;
        }
        /* 1. 达到长按阈值 (1000ms)，触发一次长按事件 */
        if ((ks->long_reported == 0) && (ks->press_ticks >= KEY_LONG_TICKS))
        {
            ks->long_reported = 1;
            ks->repeat_start_cnt = KEY_REPEAT_START_TICKS; /* 连发前缓冲 200ms */
            ks->repeat_period_cnt = 0;
            Key_PushMsg(key_id, KEY_EVENT_LONG);
        }
        /* 2. 已经触发长按，继续按住不放触发周期性连发 */
        if (ks->long_reported == 1)
        {
            if (ks->repeat_start_cnt > 0)
            {
                ks->repeat_start_cnt--;
            }
            else
            {
                ks->repeat_period_cnt++;
                if (ks->repeat_period_cnt >= KEY_REPEAT_PERIOD_TICKS)
                {
                    ks->repeat_period_cnt = 0;
                    Key_PushMsg(key_id, KEY_EVENT_REPEAT);
                }
            }
        }
    }
}


/*==================================================================
 * 6. RT-Thread 后台扫描线程入口函数
 *==================================================================*/
static void Key_ScanTask(void *parameter)
{
    uint8_t i;
    while (1)
    {
        /* 1. 扫描 3x5 硬件，结果存入 s_key_raw[15] */
        Key_ScanMatrixRaw();
        /* 2. 更新 15 个按键的独立状态机，有事件自动执行回调函数 */
        for (i = 0; i < KEY_TOTAL_NUM; i++)
        {
            Key_UpdateOneKey(i, s_key_raw[i]);
        }
        /* 3. 核心：休眠 5ms，将 CPU 释放给其他任务！ */
        rt_thread_mdelay(KEY_SCAN_PERIOD_MS);
    }
}


rt_err_t Key_TaskInit(void)
{
    uint8_t i;
    /* 1. 初始化 GPIO 引脚 */
    Key_GPIO_Init();
    /* 2. 清零状态机 */
    for (i = 0; i < KEY_TOTAL_NUM; i++)
    {
        s_key_raw[i] = 0;
        s_key_state[i].stable_level      = 0;
        s_key_state[i].last_raw          = 0;
        s_key_state[i].debounce_cnt      = 0;
        s_key_state[i].press_ticks       = 0;
        s_key_state[i].long_reported     = 0;
        s_key_state[i].repeat_start_cnt  = 0;
        s_key_state[i].repeat_period_cnt = 0;
    }

    /* 4. 静态初始化并启动 RT-Thread 扫描线程 */
    rt_thread_init(&s_key_thread,
                   "key_scan",
                   Key_ScanTask,
                   RT_NULL,
                   s_key_thread_stack,
                   sizeof(s_key_thread_stack),
                   KEY_THREAD_PRIORITY,
                   KEY_THREAD_TIMESLICE);
    return rt_thread_startup(&s_key_thread);
}