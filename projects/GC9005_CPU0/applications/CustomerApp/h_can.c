#include "h_can.h"

#include <rtthread.h>
#include "board.h"
#include "gc90xx_hal_conf.h"
#include <stdlib.h>

#define CANFD0_TX_PORT GPIOB
#define CANFD0_TX_PIN GPIO_PIN_24
#define CANFD0_RX_PORT GPIOB
#define CANFD0_RX_PIN GPIO_PIN_23
#define CANFD0_STB_PORT GPIOB
#define CANFD0_STB_PIN GPIO_PIN_18

#define CANFD1_TX_PORT GPIOA
#define CANFD1_TX_PIN GPIO_PIN_3
#define CANFD1_RX_PORT GPIOA
#define CANFD1_RX_PIN GPIO_PIN_2
#define CANFD1_STB_PORT GPIOB
#define CANFD1_STB_PIN GPIO_PIN_0

#define CAN_RX_QUEUE_SIZE 32U
#define CAN_TX_QUEUE_SIZE 64U

#define CAN_TASK_PRIORITY 2
#define CAN_TASK_STACK_SIZE 2048U
#define CAN_TASK_TIMESLICE 5

#define CAN_EVENT_RX (1UL << 0)
#define CAN_EVENT_TX (1UL << 1)

/* 1 = ISO 11898-1:2015 CAN FD（主流MCU默认），0 = Non-ISO Bosch CAN FD */
#define CAN_FD_ISO_MODE_ENABLE  1U

#define CAN_TX_STB_WAIT_MS      50U     /* 硬件STB满时最长等待时间 */

typedef struct
{
    CanBus_t bus;
    CanFrame_t frame;
} CanTxItem_t;

typedef struct
{
    CanBus_t bus;
    CANFD_MsgTypeDef message;
} CanRxItem_t;

static CANFD_HandleTypeDef s_can_handles[CAN_BUS_COUNT];
static uint8_t s_can_ready[CAN_BUS_COUNT];

rt_align(RT_ALIGN_SIZE) static rt_uint8_t s_can_task_stack[CAN_TASK_STACK_SIZE];

rt_align(RT_ALIGN_SIZE) static rt_uint8_t s_can_tx_pool[RT_MQ_BUF_SIZE(sizeof(CanTxItem_t), CAN_TX_QUEUE_SIZE)];

static struct rt_thread s_can_task;
static struct rt_messagequeue s_can_tx_queue;
static struct rt_event s_can_event;

static struct rt_event s_can_tx_done_event; /* bit0=BUS0, bit1=BUS1 硬件发完唤醒 */
static CanRxHandler_t s_rx_handler = RT_NULL;

/* 两路CAN接收中断共用一个环形队列，每项携带来源总线。 */
static CanRxItem_t s_rx_queue[CAN_RX_QUEUE_SIZE];
static volatile uint8_t rx_write_index;
static volatile uint8_t rx_read_index;
static volatile uint32_t rx_overflow_count;
/*--------------------------------------------------------*/

static int Can_BusIsValid(CanBus_t bus)
{
    return ((uint32_t)bus < (uint32_t)CAN_BUS_COUNT);
}

static CANFD_HandleTypeDef *Can_GetHandle(CanBus_t bus)
{
    if (Can_BusIsValid(bus) == 0)
    {
        return RT_NULL;
    }

    return &s_can_handles[bus];
}

static CanBus_t Can_GetBus(const CANFD_HandleTypeDef *hcanfd)
{
    if (hcanfd == &s_can_handles[CAN_BUS_0])
    {
        return CAN_BUS_0;
    }

    if (hcanfd == &s_can_handles[CAN_BUS_1])
    {
        return CAN_BUS_1;
    }

    return CAN_BUS_COUNT;
}

/* HAL中的DLC是编码值；对外接口中的length始终是实际字节数。 */
static uint8_t Can_LengthToDlc(uint8_t length,
                               uint8_t is_fd,
                               uint32_t *dlc)
{
    if (dlc == RT_NULL)
    {
        return 0U;
    }

    if (length <= 8U)
    {
        *dlc = length;
        return 1U;
    }

    if (is_fd == 0U)
    {
        return 0U;
    }

    switch (length)
    {
    case 12U:
        *dlc = CANFD_DLC_12;
        break;
    case 16U:
        *dlc = CANFD_DLC_16;
        break;
    case 20U:
        *dlc = CANFD_DLC_20;
        break;
    case 24U:
        *dlc = CANFD_DLC_24;
        break;
    case 32U:
        *dlc = CANFD_DLC_32;
        break;
    case 48U:
        *dlc = CANFD_DLC_48;
        break;
    case 64U:
        *dlc = CANFD_DLC_64;
        break;
    default:
        return 0U;
    }

    return 1U;
}

static uint8_t Can_DlcToLength(uint32_t dlc,
                               uint8_t is_fd,
                               uint8_t *length)
{
    static const uint8_t fd_lengths[16] =
        {
            0U, 1U, 2U, 3U, 4U, 5U, 6U, 7U,
            8U, 12U, 16U, 20U, 24U, 32U, 48U, 64U};

    if ((length == RT_NULL) || (dlc > CANFD_DLC_64))
    {
        return 0U;
    }

    if ((is_fd == 0U) && (dlc > CANFD_DLC_8))
    {
        *length = 8U;
    }
    else
    {
        *length = fd_lengths[dlc];
    }

    return 1U;
}

/* 最小运行时自检，防止以后误把实际长度和DLC编码混用。 */
static int Can_CodecSelfCheck(void)
{
    uint32_t dlc;
    uint8_t length;

    if ((Can_LengthToDlc(8U, 0U, &dlc) == 0U) ||
        (dlc != CANFD_DLC_8) ||
        (Can_LengthToDlc(64U, 1U, &dlc) == 0U) ||
        (dlc != CANFD_DLC_64) ||
        (Can_DlcToLength(CANFD_DLC_64, 1U, &length) == 0U) ||
        (length != 64U) ||
        (Can_LengthToDlc(9U, 1U, &dlc) != 0U))
    {
        return -1;
    }

    return 0;
}

/* 两路中断都可能进入这里，所以写索引和数据复制放在同一临界区。 */
static void Can_RxQueuePush(CanBus_t bus,
                            const CANFD_MsgTypeDef *message)
{
    rt_base_t level;
    uint8_t next_index;

    if ((Can_BusIsValid(bus) == 0) || (message == RT_NULL))
    {
        return;
    }

    level = rt_hw_interrupt_disable();
    next_index = (uint8_t)((rx_write_index + 1U) % CAN_RX_QUEUE_SIZE);

    if (next_index == rx_read_index)
    {
        rx_overflow_count++;
        rt_hw_interrupt_enable(level);
        return;
    }

    s_rx_queue[rx_write_index].bus = bus;
    s_rx_queue[rx_write_index].message = *message;
    rx_write_index = next_index;

    rt_hw_interrupt_enable(level);
}

static uint8_t Can_RxQueuePop(CanRxItem_t *item)
{
    rt_base_t level;

    if (item == RT_NULL)
    {
        return 0U;
    }

    level = rt_hw_interrupt_disable();

    if (rx_read_index == rx_write_index)
    {
        rt_hw_interrupt_enable(level);
        return 0U;
    }

    *item = s_rx_queue[rx_read_index];
    rx_read_index = (uint8_t)((rx_read_index + 1U) % CAN_RX_QUEUE_SIZE);

    rt_hw_interrupt_enable(level);
    return 1U;
}

static uint8_t Can_DecodeFrame(const CANFD_MsgTypeDef *message,
                               CanFrame_t *frame)
{
    uint8_t i;

    if ((message == RT_NULL) || (frame == RT_NULL))
    {
        return 0U;
    }

    rt_memset(frame, 0, sizeof(*frame));

    if (message->IDE == CANFD_ID_STD)
    {
        frame->id = message->StdId;
    }
    else if (message->IDE == CANFD_ID_EXT)
    {
        frame->id = message->ExtId;
        frame->is_extended = 1U;
    }
    else
    {
        return 0U;
    }

    frame->is_remote = (message->RTR == CANFD_RTR_REMOTE) ? 1U : 0U;
    frame->is_fd = (message->FDF == CANFD_Frame_CANFD) ? 1U : 0U;
    frame->brs = (message->BRS == CANFD_BRS_Enable) ? 1U : 0U;

    if (Can_DlcToLength(message->DLC,
                        frame->is_fd,
                        &frame->length) == 0U)
    {
        return 0U;
    }

    if (frame->is_remote == 0U)
    {
        for (i = 0U; i < frame->length; i++)
        {
            frame->data[i] = message->Data[i];
        }
    }

    return 1U;
}

static void Can_RxCallback(CANFD_HandleTypeDef *hcanfd)
{
    CANFD_MsgTypeDef message;
    CanBus_t bus;
    rt_bool_t received = RT_FALSE;

    bus = Can_GetBus(hcanfd);
    if (Can_BusIsValid(bus) == 0)
    {
        return;
    }

    for (;;)
    {
        rt_memset(&message, 0, sizeof(message));

        if (HAL_CANFD_GetRxMessage_IT(hcanfd, &message) != HAL_OK)
        {
            break;
        }

        Can_RxQueuePush(bus, &message);
        received = RT_TRUE;
    }

    if (received == RT_TRUE)
    {
        (void)rt_event_send(&s_can_event, CAN_EVENT_RX);
    }
}

static void Can_TxCompleteCallback(CANFD_HandleTypeDef *hcanfd)
{
    CanBus_t bus = Can_GetBus(hcanfd);

    if (Can_BusIsValid(bus) != 0)
    {
        (void)rt_event_send(&s_can_tx_done_event, (1UL << (uint32_t)bus));
    }
}

static void Can0_IRQHandler(void)
{
    rt_interrupt_enter();
    HAL_CANFD_IRQHandler(&s_can_handles[CAN_BUS_0]);
    rt_interrupt_leave();
}

static void Can1_IRQHandler(void)
{
    rt_interrupt_enter();
    HAL_CANFD_IRQHandler(&s_can_handles[CAN_BUS_1]);
    rt_interrupt_leave();
}

static void Can_MspInit(CANFD_HandleTypeDef *hcanfd)
{
    GPIO_InitTypeDef gpio = {0};

    HAL_GPIO_StructInit(&gpio);
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = GPIO_AF3;

    if (hcanfd->Instance == CANFD0)
    {
        __HAL_RCC_CANFD0_SET_PRES(hcanfd->Init.Prescaler);
        __HAL_RCC_CANFD0_FD_ENABLE();
        __HAL_RCC_CANFD0_CLK_ENABLE();
        gpio.Pin = CANFD0_TX_PIN | CANFD0_RX_PIN;
        HAL_GPIO_Init(CANFD0_TX_PORT, &gpio);
    }
    else if (hcanfd->Instance == CANFD1)
    {
        __HAL_RCC_CANFD1_SET_PRES(hcanfd->Init.Prescaler);
        __HAL_RCC_CANFD1_FD_ENABLE();
        __HAL_RCC_CANFD1_CLK_ENABLE();
        gpio.Alternate = GPIO_AF1;
        gpio.Pin = CANFD1_TX_PIN | CANFD1_RX_PIN;
        HAL_GPIO_Init(CANFD1_TX_PORT, &gpio);
    }
}

static void Can_TransceiverInit(void)
{
    GPIO_InitTypeDef gpio = {0};

    HAL_GPIO_StructInit(&gpio);
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Pin = CANFD0_STB_PIN | CANFD1_STB_PIN;

    HAL_GPIO_Init(GPIOB, &gpio);
    HAL_GPIO_WritePin(CANFD0_STB_PORT,
                      CANFD0_STB_PIN,
                      GPIO_PIN_SET);
    HAL_GPIO_WritePin(CANFD1_STB_PORT,
                      CANFD1_STB_PIN,
                      GPIO_PIN_RESET);
}

static int Can_FrameIsValid(const CanFrame_t *frame)
{
    uint32_t dlc;

    if (frame == RT_NULL)
    {
        return 0;
    }

    if (frame->is_extended != 0U)
    {
        if (frame->id > 0x1FFFFFFFU)
        {
            return 0;
        }
    }
    else if (frame->id > 0x7FFU)
    {
        return 0;
    }

    if ((frame->is_fd == 0U) && (frame->brs != 0U))
    {
        return 0;
    }

    if ((frame->is_fd != 0U) && (frame->is_remote != 0U))
    {
        return 0;
    }

    return Can_LengthToDlc(frame->length, frame->is_fd, &dlc);
}

/*硬件发送*/
static int Can_SendNow(const CanTxItem_t *item)
{
    CANFD_HandleTypeDef *hcanfd;
    CANFD_MsgTypeDef message = {0};
    uint32_t dlc;

    if ((item == RT_NULL) ||
        (Can_BusIsValid(item->bus) == 0) ||
        (s_can_ready[item->bus] == 0U) ||
        (Can_FrameIsValid(&item->frame) == 0))
    {
        return -1;
    }

    hcanfd = Can_GetHandle(item->bus);

    if (item->frame.is_extended != 0U)
    {
        message.ExtId = item->frame.id;
        message.IDE = CANFD_ID_EXT;
    }
    else
    {
        message.StdId = item->frame.id;
        /* HAL同时校验StdId和ExtId，标准帧也要给ExtId合法值。 */
        message.ExtId = item->frame.id;
        message.IDE = CANFD_ID_STD;
    }

    message.RTR = (item->frame.is_remote != 0U) ? CANFD_RTR_REMOTE : CANFD_RTR_DATA; /*帧类型，数据帧或者远程帧*/
    message.FDF = (item->frame.is_fd != 0U) ? CANFD_Frame_CANFD : CANFD_Frame_CAN20;
    message.BRS = (item->frame.brs != 0U) ? CANFD_BRS_Enable : CANFD_BRS_Disable;
    message.Timestamp = 0U;

    if (Can_LengthToDlc(item->frame.length,
                        item->frame.is_fd,
                        &dlc) == 0U)
    {
        return -1;
    }

    message.DLC = dlc;

    if ((message.RTR == CANFD_RTR_DATA) && (item->frame.length > 0U))
    {
        rt_memcpy(message.Data, item->frame.data, item->frame.length);
    }

    //return (HAL_CANFD_AddTxMessage(hcanfd, &message) == HAL_OK) ? 0 : -1;
    {
        rt_tick_t start_tick = rt_tick_get();
        rt_tick_t timeout_ticks = rt_tick_from_millisecond(CAN_TX_STB_WAIT_MS);

        /* 硬件 STB 满时等待发送完成中断空出槽位，避免连发丢帧 */
        while ((READ_REG(hcanfd->Instance->RCTRL_TCTRL_TCMD_CFGSTAT.value) & CANFD_TSSTAT) == CANFD_TSSTAT)
        {
            rt_uint32_t dummy = 0U;
            rt_tick_t elapsed = rt_tick_get() - start_tick;

            if (elapsed >= timeout_ticks)
            {
                return -2; /* 硬件邮箱超时（检查总线终端电阻或是否有节点应答） */
            }

            (void)rt_event_recv(&s_can_tx_done_event,
                                (1UL << (uint32_t)item->bus),
                                RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR,
                                timeout_ticks - elapsed,
                                &dummy);
        }
    }

    return (HAL_CANFD_AddTxMessage(hcanfd, &message) == HAL_OK) ? 0 : -1;
}

// /*把can通道和数据写入tx_queue*/
// int Can_Send(CanBus_t bus, const CanFrame_t *frame)
// {
//     CanTxItem_t item;

//     if ((Can_BusIsValid(bus) == 0) ||
//         (s_can_ready[bus] == 0U) ||
//         (Can_FrameIsValid(frame) == 0))
//     {
//         return -1;
//     }

//     item.bus = bus;
//     item.frame = *frame;

//     /*入队*/
//     if (rt_mq_send(&s_can_tx_queue, &item, sizeof(item)) != RT_EOK)
//     {
//         return -1;
//     }

//     if (rt_event_send(&s_can_event, CAN_EVENT_TX) != RT_EOK)
//     {
//         return -1;
//     }

//     return 0;
// }

int Can_SendWait(CanBus_t bus, const CanFrame_t *frame, rt_int32_t timeout_ms)
{
    CanTxItem_t item;
    rt_int32_t wait_ticks;

    if ((Can_BusIsValid(bus) == 0) ||
        (s_can_ready[bus] == 0U) ||
        (Can_FrameIsValid(frame) == 0))
    {
        return -1;
    }

    item.bus = bus;
    item.frame = *frame;
    wait_ticks = (timeout_ms > 0) ? (rt_int32_t)rt_tick_from_millisecond(timeout_ms) : 0;

    if (rt_mq_send_wait(&s_can_tx_queue, &item, sizeof(item), wait_ticks) != RT_EOK)
    {
        return -1;
    }

    if (rt_event_send(&s_can_event, CAN_EVENT_TX) != RT_EOK)
    {
        return -1;
    }

    return 0;
}

int Can_Send(CanBus_t bus, const CanFrame_t *frame)
{
    return Can_SendWait(bus, frame, 0);
}

void Can_RegisterRxHandler(CanRxHandler_t handler)
{
    rt_base_t level = rt_hw_interrupt_disable();
    s_rx_handler = handler;
    rt_hw_interrupt_enable(level);
}

static int Can_HardwareInit(CanBus_t bus)
{
    CANFD_HandleTypeDef *hcanfd;
    CANFD_FilterTypeDef filter = {0};
    HAL_StatusTypeDef result;

    hcanfd = Can_GetHandle(bus);
    if (hcanfd == RT_NULL)
    {
        return -1;
    }

    hcanfd->Instance = (bus == CAN_BUS_0) ? CANFD0 : CANFD1;
    HAL_CANFD_StructInit(hcanfd);

    hcanfd->Init.Mode = CANFD_Mode_Normal;
#if (CAN_FD_ISO_MODE_ENABLE != 0U)
    hcanfd->Init.ISO_En = CANFD_ENABLE;
#else
    hcanfd->Init.ISO_En = CANFD_DISABLE;
#endif
    hcanfd->Init.Prescaler = CANFD_PRESCALER_2;
    hcanfd->Init.Baudrate_slow = CANFD_BAUDRATE_500kbps;
    hcanfd->Init.Baudrate_fast = CANFD_BAUDRATE_2mbps;
    hcanfd->MspInitCallback = Can_MspInit;

    result = HAL_CANFD_Init(hcanfd);
    if (result != HAL_OK)
    {
        rt_kprintf("[CAN%u] hardware init failed: %d\r\n",
                   (unsigned int)bus,
                   result);
        return -1;
    }

    /* Mask位为1表示忽略该位，因此这里放行标准帧和扩展帧。 */
    filter.FilterId = 0xFFFFFFFFU;
    filter.FilterMaskId = 0xFFFFFFFFU;
    filter.FilterBank = CANFD_ACRAMR_0;
    filter.FilterMode = CANFD_Filter_STD_EXT;

    result = HAL_CANFD_ConfigFilter(hcanfd, &filter);
    if (result != HAL_OK)
    {
        rt_kprintf("[CAN%u] filter init failed: %d\r\n",
                   (unsigned int)bus,
                   result);
        return -1;
    }
    
    result = HAL_CANFD_RegisterCallback(
        hcanfd,
        HAL_CANFD_RX_MSG_CB_ID,
        Can_RxCallback);
    if (result != HAL_OK)
    {
        rt_kprintf("[CAN%u] RX callback register failed: %d\r\n",
                   (unsigned int)bus,
                   result);
        return -1;
    }
    result = HAL_CANFD_RegisterCallback(
        hcanfd,
        HAL_CANFD_TX_SEC_COMPLETE_CB_ID,
        Can_TxCompleteCallback);
    
    if (result != HAL_OK)
    {
        rt_kprintf("[CAN%u] TX callback register failed: %d\r\n",
                   (unsigned int)bus,
                   result);
        return -1;
    }
    
    /*注册can1和can2的接收中断函数*/
    if (bus == CAN_BUS_0)
    {
        ECLIC_Register_IRQ(CANFD0_IRQn,
                           ECLIC_NON_VECTOR_INTERRUPT,
                           ECLIC_LEVEL_TRIGGER,
                           2,
                           0,
                           Can0_IRQHandler);
    }
    else
    {
        ECLIC_Register_IRQ(CANFD1_IRQn,
                           ECLIC_NON_VECTOR_INTERRUPT,
                           ECLIC_LEVEL_TRIGGER,
                           2,
                           0,
                           Can1_IRQHandler);
    }

    // HAL_CANFD_ClearITFlag(hcanfd, CANFD_FLAG_RIF);
    // HAL_CANFD_IT_Enable(hcanfd, CANFD_IT_RIE);

    HAL_CANFD_ClearITFlag(hcanfd, CANFD_FLAG_RIF | CANFD_FLAG_TSIF);
    HAL_CANFD_IT_Enable(hcanfd, CANFD_IT_RIE | CANFD_IT_TSIE);

    HAL_CANFD_AutoReTxCtrl(hcanfd, CANFD_TBSEL_STB, false);
    HAL_CANFD_AutoReTxCtrl(hcanfd, CANFD_TBSEL_PTB, false);

    s_can_ready[bus] = 1U;
    rt_kprintf("[CAN%u] init OK, nominal=500kbps, data=2Mbps, ISO=%u\r\n",
               (unsigned int)bus,
               (unsigned int)CAN_FD_ISO_MODE_ENABLE);

    return 0;
}

static void Can_ProcessRx(void)
{
    CanRxItem_t item;
    CanFrame_t frame;

    while (Can_RxQueuePop(&item) != 0U)
    {
        if (Can_DecodeFrame(&item.message, &frame) != 0U)
        {
            CanRxHandler_t handler = s_rx_handler;
            if ((handler != RT_NULL) && (handler(item.bus, &frame) != 0))
            {
                continue; /* 已被 OTA 模块消费 */
            }
            // CanProtocol_HandleRxFrame(item.bus, &frame);
            //(void)Pump_Control_PostCanRx(item.bus, &frame);
        }
        else
        {
            rt_kprintf("[CAN%u] invalid RX frame dropped\r\n",
                       (unsigned int)item.bus);
        }
    }
}

/*将队列里的数据通过硬件发送出去*/
static void Can_ProcessTx(void)
{
    CanTxItem_t item;
    rt_ssize_t length;

    for (;;)
    {
        length = rt_mq_recv(&s_can_tx_queue,
                            &item,
                            sizeof(item),
                            0);

        if (length != (rt_ssize_t)sizeof(item))
        {
            break;
        }

        if (Can_SendNow(&item) != 0)
        {
            rt_kprintf("[CAN%u] hardware send failed: id=0x%lX\r\n",
                       (unsigned int)item.bus,
                       (unsigned long)item.frame.id);
        }
    }
}

static void Can_MainTask(void *parameter)
{
    rt_uint32_t received_event;

    (void)parameter;
    rt_kprintf("[CAN] CanTask started\r\n");

    for (;;)
    {
        if (rt_event_recv(&s_can_event,
                          CAN_EVENT_RX | CAN_EVENT_TX,
                          RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR,
                          RT_WAITING_FOREVER,
                          &received_event) != RT_EOK)
        {
            continue;
        }

        if ((received_event & CAN_EVENT_RX) != 0U)
        {
            Can_ProcessRx();
        }

        if ((received_event & CAN_EVENT_TX) != 0U)
        {
            Can_ProcessTx();
        }
    }
}

rt_err_t Can_TaskInit(void)
{
    rt_err_t result;

    if (Can_CodecSelfCheck() != 0)
    {
        rt_kprintf("[CAN] DLC check failed\r\n");
        return -RT_ERROR;
    }

    rt_memset(s_can_ready, 0, sizeof(s_can_ready));
    rx_write_index = 0U;
    rx_read_index = 0U;
    rx_overflow_count = 0U;

    result = rt_event_init(&s_can_event, "can_evt", RT_IPC_FLAG_FIFO);
    if (result != RT_EOK)
    {
        rt_kprintf("[CAN] event init failed: %d\r\n", result);
        return result;
    }

    result = rt_event_init(&s_can_tx_done_event, "can_txd", RT_IPC_FLAG_FIFO);
    if (result != RT_EOK)
    {
        rt_kprintf("[CAN] tx_done event init failed: %d\r\n", result);
        return result;
    }

    result = rt_mq_init(&s_can_tx_queue,
                        "can_tx",
                        s_can_tx_pool,
                        sizeof(CanTxItem_t),
                        sizeof(s_can_tx_pool),
                        RT_IPC_FLAG_FIFO);
    if (result != RT_EOK)
    {
        rt_kprintf("[CAN] TX queue init failed: %d\r\n", result);
        return result;
    }

    result = rt_thread_init(&s_can_task,
                            "CanTask",
                            Can_MainTask,
                            RT_NULL,
                            s_can_task_stack,
                            sizeof(s_can_task_stack),
                            CAN_TASK_PRIORITY,
                            CAN_TASK_TIMESLICE);
    if (result != RT_EOK)
    {
        rt_kprintf("[CAN] thread init failed: %d\r\n", result);
        return result;
    }

    Can_TransceiverInit();

    if ((Can_HardwareInit(CAN_BUS_0) != 0) ||
        (Can_HardwareInit(CAN_BUS_1) != 0))
    {
        rt_kprintf("[CAN] hardware init failed\r\n");
        return -RT_ERROR;
    }

    result = rt_thread_startup(&s_can_task);
    if (result != RT_EOK)
    {
        rt_kprintf("[CAN] thread startup failed: %d\r\n", result);
    }

    return result;
}



static int cmd_can1_tx_burst(int argc, char **argv)
{
    uint32_t count = 40U;
    uint32_t ok_cnt = 0U;
    uint32_t fail_cnt = 0U;
    rt_tick_t t0;
    CanFrame_t frame;

    if (argc >= 2)
    {
        count = (uint32_t)atoi(argv[1]);
        if (count == 0U)
        {
            count = 40U;
        }
    }

    rt_memset(&frame, 0, sizeof(frame));
    frame.id = 0x700U;
    frame.is_extended = 0U;
    frame.is_remote = 0U;
    frame.is_fd = 1U;
    frame.brs = 1U;
    frame.length = 64U;

    t0 = rt_tick_get();
    for (uint32_t i = 0U; i < count; i++)
    {
        frame.data[0] = 0x04U;
        frame.data[1] = (uint8_t)(i & 0xFFU);
        frame.data[2] = (uint8_t)((i >> 8) & 0xFFU);
        frame.data[3] = (uint8_t)(i % 35U);
        for (uint32_t j = 4U; j < 64U; j++)
        {
            frame.data[j] = (uint8_t)(i + j);
        }

        if (Can_SendWait(CAN_BUS_1, &frame, 100) == 0)
        {
            ok_cnt++;
        }
        else
        {
            fail_cnt++;
        }
    }

    rt_kprintf("[CAN1_TEST] enqueue ok=%lu, fail=%lu, cost=%lu ms\r\n",
               (unsigned long)ok_cnt,
               (unsigned long)fail_cnt,
               (unsigned long)((rt_tick_get() - t0) * 1000U / RT_TICK_PER_SECOND));
    return 0;
}
MSH_CMD_EXPORT_ALIAS(cmd_can1_tx_burst, can1_burst, test CAN1 64B CANFD burst tx);
