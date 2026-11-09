#include "h_uart5.h"
#include "board.h"
#include "gc90xx_hal.h"
#include "UserInterface.h"

#include "h_Uican.h"


#define UART5_RX_RING_SIZE    128U


static UART_HandleTypeDef s_huart5;

/* 环形缓冲区 */
static volatile uint8_t  s_rx_ring[UART5_RX_RING_SIZE];
static volatile uint16_t s_rx_write = 0;
static volatile uint16_t s_rx_read = 0;

/* 当前模式记录 */
static CarMode_t s_curr_mode = CAR_MODE_UNKNOWN;


/*====================================================================
 * 中断服务函数
 *====================================================================*/
static void UART5_IRQHandler(void)
{
    rt_interrupt_enter();

    uint32_t sr = s_huart5.Instance->SR;

    /* 只要有数据到达 (RXNE) 或者发生了溢出 (ORE) */
    if (sr & (UART_FLAG_RXNE | UART_FLAG_ORE))/*表示接收寄存器已有数据，可以读走了*/
    {
        /* 
         * 关键点：
         * 1. 读出有效数据存入队列；
         * 2. 读 DR 动作由硬件自动把 RXNE 标志清零，不存在软件清除的竞态丢失窗口！
         * 3. 之前读了 SR，现在读了 DR，刚好满足硬件清除 ORE 的序列，一箭双雕！
         */
        uint8_t data = (uint8_t)(s_huart5.Instance->DR & 0xFF);/* 读 DR 拿走一字节数据并清除 RXNE 和 ORE */

        uint16_t next_write = (s_rx_write + 1U) % UART5_RX_RING_SIZE;
        if (next_write != s_rx_read)
        {
            s_rx_ring[s_rx_write] = data;
            s_rx_write = next_write;
        }
    }

    rt_interrupt_leave();
}


/*====================================================================
 * 硬件初始化
 *====================================================================*/
int UserUart5_Init(uint32_t baudrate)
{
    GPIO_InitTypeDef gpio = {0};

    s_rx_write = 0;
    s_rx_read = 0;
    s_curr_mode = CAR_MODE_UNKNOWN;

    /* 1. 配置 PB6(TX) / PB7(RX)，复用 AF3 */
    HAL_GPIO_StructInit(&gpio);

    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = (uint32_t)GPIO_AF3;
    gpio.Pin = GPIO_PIN_6 | GPIO_PIN_7;
    HAL_GPIO_Init(GPIOB, &gpio);

    /* 2. 配置 UART5 寄存器 (8N1) */
    s_huart5.Instance = UART5;
    HAL_UART_StructInit(&(s_huart5.Init));

    s_huart5.Init.BaudRate = baudrate;
    s_huart5.Init.WordLength = UART_WORDLENGTH_8B;
    s_huart5.Init.StopBits = UART_STOPBITS_1;
    s_huart5.Init.Parity = UART_PARITY_NONE;
    s_huart5.Init.Mode = UART_MODE_TX_RX;
    s_huart5.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    s_huart5.Init.ClockSource  = 0;

    if (HAL_UART_Init(&s_huart5) != HAL_OK)
    {
        rt_kprintf("[UART5] init failed!\r\n");
        return -1;
    }

    /* 3. 注册中断服务函数 */
    ECLIC_Register_IRQ(UART5_IRQn,
                       ECLIC_NON_VECTOR_INTERRUPT,
                       ECLIC_LEVEL_TRIGGER,
                       2, 0,
                       UART5_IRQHandler);
    __HAL_UART_ENABLE_IT(&s_huart5, UART_IT_RXNE);/* 使能 RXNE 中断 */

    rt_kprintf("[UART5] Mode Controller init OK (PB6=TX, PB7=RX)\r\n");
    return 0;
}

/*====================================================================
 * 状态机（逐字节解析你的三条指令）
 *====================================================================*/
typedef enum
{
    STATE_WAIT_AA = 0,
    STATE_WAIT_55,
    STATE_WAIT_03,
    STATE_WAIT_88,
    STATE_WAIT_MODE,
    STATE_WAIT_CHECK
} ParseState_t;

static void Parse_FeedByte(uint8_t byte)
{
    static ParseState_t state = STATE_WAIT_AA;
    static uint8_t temp_mode = 0;

    switch(state)
    {
        case STATE_WAIT_AA :
            if (byte == 0xAA)
                state = STATE_WAIT_55;
            break;
        case STATE_WAIT_55 :
            if (byte == 0x55)
                state = STATE_WAIT_03;
            else
                state = STATE_WAIT_AA;
            break;
        case STATE_WAIT_03 :
            if (byte == 0x03)
                state = STATE_WAIT_88;
            else
                state = (byte == 0xAA) ? STATE_WAIT_55 : STATE_WAIT_AA;
            break;
        case STATE_WAIT_88 :
            if (byte == 0x88)
                state = STATE_WAIT_MODE;
            else
                state = (byte == 0xAA) ? STATE_WAIT_55 : STATE_WAIT_AA;
            break;
        case STATE_WAIT_MODE :
            if (byte == 0x01 || byte == 0x02 || byte == 0x03)
            {
                temp_mode = byte;
                state = STATE_WAIT_CHECK;
            }
            else
            {
                state = (byte == 0xAA) ? STATE_WAIT_55 : STATE_WAIT_AA;
            }
            break;
        case STATE_WAIT_CHECK :
            // 校验尾字节匹配关系：
            // 01 -> 76 (舒适)
            // 02 -> 75 (标准)
            // 03 -> 74 (运动)
            if ((temp_mode== 0x01 && byte == 0x76) ||
                (temp_mode== 0x02 && byte == 0x75) ||
                (temp_mode== 0x03 && byte == 0x74))
            {
                /* 校验 100% 通过！设置当前模式并执行动作 */
                s_curr_mode = (CarMode_t)temp_mode;

                if (s_curr_mode == CAR_MODE_COMFORT)
                {
                    CanTxApp_HandleUiWrite(5001, (uint32_t)s_curr_mode - 1U);//更新报文模式字节数据
                    rt_kprintf("[UART5-CMD] >>> 收到模式: 【舒适】 <<<\r\n");
                    
                     pUserInterface->set_value_to_num_reg(9999, 0);
                }
                else if (s_curr_mode == CAR_MODE_STANDARD)
                {
                    CanTxApp_HandleUiWrite(5001, (uint32_t)s_curr_mode - 1U);
                    rt_kprintf("[UART5-CMD] >>> 收到模式: 【标准】 <<<\r\n");
                    pUserInterface->set_value_to_num_reg(9999, 1);
                }
                else if (s_curr_mode == CAR_MODE_SPORT)
                {
                    CanTxApp_HandleUiWrite(5001, (uint32_t)s_curr_mode - 1);
                    rt_kprintf("[UART5-CMD] >>> 收到模式: 【运动】 <<<\r\n");
                    pUserInterface->set_value_to_num_reg(9999, 2);
                }
            }
            else
            {
                rt_kprintf("[UART5-CMD] Checksum error! mode=0x%02X, check=0x%02X\r\n", temp_mode, byte);
            }

            state = (byte == 0xAAU) ? STATE_WAIT_55 : STATE_WAIT_AA;
            break;

        default:
            state = STATE_WAIT_AA;
            break;
    }
}


void UserUart5_Process(void)
{
    while (s_rx_read != s_rx_write)
    {
        uint8_t ch = s_rx_ring[s_rx_read];
        s_rx_read = (s_rx_read + 1U) % UART5_RX_RING_SIZE;

        // 喂进状态机处理
        Parse_FeedByte(ch);
    }
}

CarMode_t UserUart5_GetCurrMode(void)
{
    return s_curr_mode;
}