#include "DiagPlatform.h"
#include "DiagNWL.h"

#include "SID_28.h"
#include "DiagTimer.h"

//#include "core_rv32.h"
#include <csi_config.h>
//#include "csi_irq.h"
//#include "csi_irq_vectors.h"
#include "upgrade_c1.h"


xTaskHandle     CanRxTaskHandle;
QueueHandle_t CanRxQueue;

static int g_i32RxErrCnt = 0;
static bool g_bCanInited = FALSE;



static CANFD_MsgTypeDef rx_msg;
static CANFD_MsgTypeDef tx_msg;
static CANFD_HandleTypeDef gcanfd;

static CAN_MsgTypeDef       tx_msg_can;
static CAN_MsgTypeDef       rx_msg_can;
static CAN_HandleTypeDef    gcan;

extern CanFrameType Can_Frame;

#ifndef CONFIG_KERNEL_NONE
#include <csi_kernel.h>
#endif
#if(defined CONFIG_CSI_NON_VECTOR && CONFIG_CSI_NON_VECTOR == 1U)
static void CANDIAG_vCanFdIRQHandler(void)
#else
static ATTRIBUTE_ISR void CANDIAG_vCanFdIRQHandler(void)
#endif
{
    //CSI_INTRPT_ENTER();
    rt_interrupt_enter();
    //HAL_CANFD_IRQHandler(&gcanfd);
    HAL_CANFD_RxMsgCallback(&gcanfd);
    
    //CSI_INTRPT_EXIT();
    rt_interrupt_leave();
}

#if(defined CONFIG_CSI_NON_VECTOR && CONFIG_CSI_NON_VECTOR == 1U)
static void CANDIAG_vCanIRQHandler(void)
#else
static ATTRIBUTE_ISR void CANDIAG_vCanIRQHandler(void)
#endif
{
    //CSI_INTRPT_ENTER();
    rt_interrupt_enter();
    //HAL_CANFD_IRQHandler(&gcanfd);
    HAL_CAN_RxMsgCallback(&gcan);

    //CSI_INTRPT_EXIT();
    rt_interrupt_leave();
}


void CANDIAG_vCanFd_MspInit(CANFD_HandleTypeDef *hcanfd)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    uint32_t rxPin, txPin;
    GPIO_TypeDef* rxPort;
    GPIO_TypeDef* txPort;
        
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    rxPort = SYN_GET_CAN_RX_PORT;
    rxPin = SYN_GET_CAN_RX_PIN;
    txPort = SYN_GET_CAN_TX_PORT;
    txPin = SYN_GET_CAN_TX_PIN;
    
    if(hcanfd->Instance == CANFD0)
    {
        /* Peripheral clock enable
        PA0      ------> CANFD0_RX
        PA1      ------> CANFD0_TX
        PA2      ------> CANFD1_RX
        PA3      ------> CANFD1_TX
        */
        __HAL_RCC_CANFD0_SET_PRES(hcanfd->Init.Prescaler);
        __HAL_RCC_CANFD0_FD_ENABLE();
        __HAL_RCC_CANFD0_CLK_ENABLE();
        if((GPIO_PIN_0 == rxPin) && (GPIO_PIN_1 == txPin) && (GPIOA == rxPort) && (GPIOA == txPort))
        {
            GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
            GPIO_InitStruct.Pin = rxPin | txPin;
            HAL_GPIO_Init(rxPort, &GPIO_InitStruct);
        }
        else
        {
            /* Record error */
            SYN_ERR_LOG(EM_enErrCanInitFail, EM_enErrLevelFatal);
            /* Depend on FAE request, initialization failing will hold on here */
            while(1);
        }
        
    }
    else if(hcanfd->Instance == CANFD1)
    {
        __HAL_RCC_CANFD1_SET_PRES(hcanfd->Init.Prescaler);
        __HAL_RCC_CANFD1_FD_ENABLE();
        __HAL_RCC_CANFD1_CLK_ENABLE();
        if((GPIO_PIN_2 == rxPin) && (GPIO_PIN_3 == txPin) && (GPIOA == rxPort) && (GPIOA == txPort))
        {
            GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
            GPIO_InitStruct.Pin = rxPin | txPin;
            HAL_GPIO_Init(rxPort, &GPIO_InitStruct);
        }
        else
        {
            /* Record error */
            SYN_ERR_LOG(EM_enErrCanInitFail, EM_enErrLevelFatal);
            /* Depend on FAE request, initialization failing will hold on here */
            while(1);
        }
    }
    /* Peripheral clock enable */
}

void CANDIAG_vCan_MspInit(CAN_HandleTypeDef *hcan)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    uint32_t rxPin, txPin;
    GPIO_TypeDef* rxPort;
    GPIO_TypeDef* txPort;

    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    rxPort = SYN_GET_CAN_RX_PORT;
    rxPin = SYN_GET_CAN_RX_PIN;
    txPort = SYN_GET_CAN_TX_PORT;
    txPin = SYN_GET_CAN_TX_PIN;

    /* Peripheral clock enable */
    /**CAN GPIO Configuration
    PC28      ------> CAN0_RX
    PC29      ------> CAN0_TX
    PC30      ------> CAN1_RX
    PC31      ------> CAN1_TX
    */
    if(hcan->Instance == CAN0)
    {
        HAL_RCC_ResetCAN0();
        __HAL_RCC_CAN0_CLK_ENABLE();
        if((GPIO_PIN_28 == rxPin) && (GPIO_PIN_29 == txPin) && (GPIOC == rxPort) && (GPIOC == txPort))
        {
            GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
            GPIO_InitStruct.Pin = rxPin | txPin;
            HAL_GPIO_Init(rxPort, &GPIO_InitStruct);
        }
#if defined(CHIP_100PINS)
        else if ((GPIO_PIN_0 == rxPin) && (GPIO_PIN_1 == txPin) && (GPIOC == rxPort) && (GPIOC == txPort)) {
            GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
            GPIO_InitStruct.Pin = rxPin | txPin;
            HAL_GPIO_Init(rxPort, &GPIO_InitStruct);
        }
#endif
        else
        {
            /* Record error */
            SYN_ERR_LOG(EM_enErrCanInitFail, EM_enErrLevelFatal);
            /* Depend on FAE request, initialization failing will hold on here */
            while(1);
        }

    }
    else if(hcan->Instance == CAN1)
    {
        HAL_RCC_ResetCAN1();
        __HAL_RCC_CAN1_CLK_ENABLE();
        if((GPIO_PIN_29 == rxPin) && (GPIO_PIN_30 == txPin) && (GPIOC == rxPort) && (GPIOC == txPort))
        {
            GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
            GPIO_InitStruct.Pin = rxPin | txPin;
            HAL_GPIO_Init(rxPort, &GPIO_InitStruct);
        }
#if defined(CHIP_100PINS)
        else if ((GPIO_PIN_2 == rxPin) && (GPIO_PIN_3 == txPin) && (GPIOC == rxPort) && (GPIOC == txPort)) {
            GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
            GPIO_InitStruct.Pin = rxPin | txPin;
            HAL_GPIO_Init(rxPort, &GPIO_InitStruct);
        }
#endif
        else
        {
            /* Record error */
            SYN_ERR_LOG(EM_enErrCanInitFail, EM_enErrLevelFatal);
            /* Depend on FAE request, initialization failing will hold on here */
            while(1);
        }
    }
    /* Peripheral clock enable */
}

void CANDIAG_vCanFd_MspDeInit(CANFD_HandleTypeDef *hcanfd)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    uint32_t rxPin, txPin;
    GPIO_TypeDef* rxPort;
    GPIO_TypeDef* txPort;

    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;

    rxPort = SYN_GET_CAN_RX_PORT;
    rxPin = SYN_GET_CAN_RX_PIN;
    txPort = SYN_GET_CAN_TX_PORT;
    txPin = SYN_GET_CAN_TX_PIN;

    if(hcanfd->Instance == CANFD0)
    {
        __HAL_RCC_CANFD0_FD_DISABLE();
        __HAL_RCC_CANFD0_CLK_DISABLE();
    }
    else if(hcanfd->Instance == CANFD1)
    {
        __HAL_RCC_CANFD1_FD_DISABLE();
        __HAL_RCC_CANFD1_CLK_DISABLE();
    }
    else
    {

    }

    GPIO_InitStruct.Pin = rxPin | txPin;
    HAL_GPIO_Init(rxPort, &GPIO_InitStruct);
}

void CANDIAG_vCanTransceiverInit(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    uint32_t ctrlPin;
    GPIO_TypeDef* ctrlPort;

    if(SYN_GET_CAN_IF_TRANSCEIVER_CTRL)
    {
        ctrlPin = SYN_GET_CAN_TRANSCEIVER_PIN;
        ctrlPort = SYN_GET_CAN_TRANSCEIVER_PORT;
            
        HAL_GPIO_StructInit(&GPIO_InitStruct);
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull = GPIO_PULLUP;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        GPIO_InitStruct.Pin = ctrlPin;
        HAL_GPIO_Init(ctrlPort, &GPIO_InitStruct);

        HAL_GPIO_WritePin(ctrlPort, ctrlPin, GPIO_PIN_SET);
    }
    
}


void CANDIAG_vCanFdHwInit(void)
{
    CANFD_FilterTypeDef filter;

    gcanfd.Instance = SYN_GET_CAN_CHANEL;
    
    /* Instead of calling HAL_CANFD_StructInit(&gcanfd) */
    gcanfd.Init.Mode = CANFD_Mode_Normal;
    gcanfd.Init.ISO_En = CANFD_DISABLE;
#if(defined CHIP_GC9005)
    gcanfd.Init.Prescaler = CANFD_PRESCALER_2;
#elif(defined CHIP_GC9002)
    gcanfd.Init.Prescaler = CANFD_PRESCALER_12;
#endif
    gcanfd.Init.Baudrate_slow = SYN_GET_CAN_BAUD_SLOW;
    gcanfd.Init.Baudrate_fast = SYN_GET_CAN_BAUD_FAST;

    /* Self-defined CanFd_MspInit callback function */
    gcanfd.MspInitCallback = CANDIAG_vCanFd_MspInit;
    gcanfd.MspDeInitCallback = CANDIAG_vCanFd_MspDeInit;
    HAL_CANFD_Init(&gcanfd);
    
    /* CAN Filter Init */
    filter.FilterId = SYN_GET_CAN_FILTER_ID0;   //ID
    filter.FilterMaskId = SYN_GET_CAN_FILTER_MASK0;
    filter.FilterBank = CANFD_ACRAMR_0;         //Filter Bank0
    filter.FilterMode = CANFD_Filter_STD;   //accept both standard and extend frame
    HAL_CANFD_ConfigFilter(&gcanfd, &filter);

    filter.FilterId = SYN_GET_CAN_FILTER_ID1;   //ID
    filter.FilterMaskId = SYN_GET_CAN_FILTER_MASK1;
    filter.FilterBank = CANFD_ACRAMR_1;         //Filter Bank1
    filter.FilterMode = CANFD_Filter_STD;   //accept both standard and extend frame
    HAL_CANFD_ConfigFilter(&gcanfd, &filter);

    IRQn_Type IRQn = CANFD0_IRQn;
    switch((uint32_t)(gcanfd.Instance))
    {
        case (uint32_t)CANFD0:
            IRQn = CANFD0_IRQn;
            break;
        case (uint32_t)CANFD1:
            IRQn = CANFD1_IRQn;
            break;
        case (uint32_t)CAN0:
            IRQn = CAN0_IRQn;
            break;
        case (uint32_t)CAN1:
            IRQn = CAN1_IRQn;
            break;
        default:
            break;
    }
    ECLIC_Register_IRQ(IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 3, CANDIAG_vCanFdIRQHandler);

    HAL_CANFD_AutoReTxCtrl(&gcanfd, CANFD_TBSEL_STB, false);
    HAL_CANFD_AutoReTxCtrl(&gcanfd, CANFD_TBSEL_PTB, false);

    HAL_CANFD_IT_Enable(&gcanfd, CANFD_RIE);
    
    /* CAN Transceiver initialization here */
    CANDIAG_vCanTransceiverInit();
    g_bCanInited = TRUE;
}

void CANDIAG_vCanHwInit(void)
{
    CAN_FilterTypeDef filter;

    gcan.Instance = (CAN_TypeDef*)SYN_GET_CAN_CHANEL;
    HAL_CAN_StructInit(&gcan);

    /* Instead of calling HAL_CANFD_StructInit(&gcanfd) */
    gcan.Init.Mode      = CAN_MODE_NORMAL;
    if(SYN_GET_CAN_BAUD_SLOW == CANFD_BAUDRATE_250kbps)
    {
        gcan.Init.BaudRate  = CAN_BaudRate_250k;
    }else if (SYN_GET_CAN_BAUD_SLOW == CANFD_BAUDRATE_500kbps){
        gcan.Init.BaudRate  = CAN_BaudRate_500k;
    }else if (SYN_GET_CAN_BAUD_SLOW == CANFD_BAUDRATE_1mbps){
        gcan.Init.BaudRate  = CAN_BaudRate_1000k;
    }

    /* Self-defined CanFd_MspInit callback function */
    gcan.MspInitCallback = CANDIAG_vCan_MspInit;
    HAL_CAN_Init(&gcan);

    /* CAN Filter Init */
    uint32_t id = SYN_GET_CAN_FILTER_ID0;
    uint32_t id_mask = SYN_GET_CAN_FILTER_MASK0;
    filter.FilterIdHigh     = CAN_GET_STD_ID_SGL_MSB(id, 0);
    filter.FilterIdLow      = CAN_GET_EXT_ID_SGL_LSB(id, 0);
    filter.FilterMaskIdHigh = CAN_GET_STD_MSK_SGL_MSB(id_mask, 0);   //ID
    filter.FilterMaskIdLow  = CAN_GET_STD_MSK_SGL_LSB(id_mask, 0);
    filter.FilterBank   = CAN_ACRAMR_1;         //筛选器组1
    filter.FilterMode   = CAN_SingleFilter_Mode;   //accept both standard and extend frame
    HAL_CAN_ConfigFilter(&gcan, &filter);

    id = SYN_GET_CAN_FILTER_ID1;
    id_mask = SYN_GET_CAN_FILTER_MASK1;
    filter.FilterIdHigh     = CAN_GET_EXT_ID_SGL_MSB(id, 0);
    filter.FilterIdLow      = CAN_GET_EXT_ID_SGL_LSB(id, 0);
    filter.FilterMaskIdHigh = CAN_GET_EXT_MSK_SGL_MSB(id_mask, 0);
    filter.FilterMaskIdLow  = CAN_GET_EXT_MSK_SGL_LSB(id_mask, 0);
    filter.FilterBank   = CAN_ACRAMR_2;         //筛选器组2
    filter.FilterMode   = CAN_SingleFilter_Mode;   //accept both standard and extend frame
    HAL_CAN_ConfigFilter(&gcan, &filter);

    IRQn_Type IRQn = CAN0_IRQn;
    switch((uint32_t)(gcan.Instance))
    {
        case (uint32_t)CAN0:
            IRQn = CAN0_IRQn;
            break;
        case (uint32_t)CAN1:
            IRQn = CAN1_IRQn;
            break;
        default:
            break;
    }
    ECLIC_Register_IRQ(IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 3, CANDIAG_vCanIRQHandler);

    __HAL_CAN_IT_ENABLE(&gcan,CAN_IT_ERR_ENABLE|CAN_IT_RX_ENABLE);

    /* CAN Transceiver initialization here */
    CANDIAG_vCanTransceiverInit();
    g_bCanInited = TRUE;
}

void CANDIAG_vCanFdHwDeInit(void)
{
    if(g_bCanInited)
    {
        if(gcanfd.Instance != NULL)
        {
            HAL_CANFD_DeInit(&gcanfd);
        }

        if(gcan.Instance != NULL)
        {
            HAL_CAN_DeInit(&gcan);
        }

        g_bCanInited = FALSE;
    }
}


uint32_t CAN_SendDiagMessage( uint32_t	id, uint8_t* pdata, uint8_t dlc, uint32_t channel)
{
    if((gcanfd.Instance == CANFD0)
            || (gcanfd.Instance == CANFD1) )
    {
        tx_msg.StdId = id;                      //Standand ID
        tx_msg.ExtId = 0;                       //extended ID
        tx_msg.DLC = dlc;                       //data length
        tx_msg.BRS = CANFD_BRS_Disable;         //if need switch Band rate
        tx_msg.FDF = CANFD_Frame_CAN20;         //Frame Type
        tx_msg.RTR = CANFD_RTR_DATA;            //RTR Type
        tx_msg.IDE = CANFD_ID_STD;              //CAN Frame Type
        tx_msg.Data[0] = pdata[0];
        tx_msg.Data[1] = pdata[1];
        tx_msg.Data[2] = pdata[2];
        tx_msg.Data[3] = pdata[3];
        tx_msg.Data[4] = pdata[4];
        tx_msg.Data[5] = pdata[5];
        tx_msg.Data[6] = pdata[6];
        tx_msg.Data[7] = pdata[7];
        memset(&tx_msg.Data[8], 0x3C, 56);
        tx_msg.Timestamp = 0;

        return HAL_CANFD_AddTxMessage(&gcanfd, &tx_msg);

    }else if ((gcan.Instance == CAN0)
            || (gcan.Instance == CAN1) )
    {
        tx_msg_can.StdId = id;                      //Standand ID
        tx_msg_can.ExtId = 0;                       //extended ID
        tx_msg_can.DLC = dlc;                       //data length
        tx_msg_can.RTR = CAN_RTR_DATA;              //RTR Type
        tx_msg_can.IDE = CAN_ID_STD;                //CAN Frame Type
        tx_msg_can.Data[0] = pdata[0];
        tx_msg_can.Data[1] = pdata[1];
        tx_msg_can.Data[2] = pdata[2];
        tx_msg_can.Data[3] = pdata[3];
        tx_msg_can.Data[4] = pdata[4];
        tx_msg_can.Data[5] = pdata[5];
        tx_msg_can.Data[6] = pdata[6];
        tx_msg_can.Data[7] = pdata[7];
//        memset(&tx_msg_can.Data[8], 0x3C, 56);
        tx_msg_can.Timestamp = 0;

        return HAL_CAN_TxMessage(&gcan, &tx_msg_can, 100);
    }

}


uint32_t CAN_SendDiagMessageIsr(uint32_t id, uint8_t* pdata, uint8_t dlc, uint32_t channel)
{
    if((gcanfd.Instance == CANFD0)
            || (gcanfd.Instance == CANFD1) )
    {
        CANFD_MsgTypeDef canFD_msg;

        canFD_msg.StdId = id;                  //Standand ID
        canFD_msg.ExtId = 0;                   //extended ID
        canFD_msg.DLC = dlc;                   //data length
        canFD_msg.BRS = CANFD_BRS_Disable;     //if need switch Band rate
        canFD_msg.FDF = CANFD_Frame_CAN20;     //Frame Type
        canFD_msg.RTR = CANFD_RTR_DATA;        //RTR Type
        canFD_msg.IDE = CANFD_ID_STD;          //CAN Frame Type
        canFD_msg.Data[0] = pdata[0];
        canFD_msg.Data[1] = pdata[1];
        canFD_msg.Data[2] = pdata[2];
        canFD_msg.Data[3] = pdata[3];
        canFD_msg.Data[4] = pdata[4];
        canFD_msg.Data[5] = pdata[5];
        canFD_msg.Data[6] = pdata[6];
        canFD_msg.Data[7] = pdata[7];
        memset(&canFD_msg.Data[8], 0x3C, 56);
        canFD_msg.Timestamp = 0;

        return HAL_CANFD_AddTxMessage(&gcanfd, &canFD_msg);

    }else if ((gcan.Instance == CAN0)
            || (gcan.Instance == CAN1) )
    {
        CAN_MsgTypeDef can_msg;

        can_msg.StdId = id;                  //Standand ID
        can_msg.ExtId = 0;                   //extended ID
        can_msg.DLC = dlc;                   //data length
        can_msg.RTR = CAN_RTR_DATA;        //RTR Type
        can_msg.IDE = CAN_ID_STD;          //CAN Frame Type
        can_msg.Data[0] = pdata[0];
        can_msg.Data[1] = pdata[1];
        can_msg.Data[2] = pdata[2];
        can_msg.Data[3] = pdata[3];
        can_msg.Data[4] = pdata[4];
        can_msg.Data[5] = pdata[5];
        can_msg.Data[6] = pdata[6];
        can_msg.Data[7] = pdata[7];
//        memset(&can_msg.Data[8], 0x3C, 56);
        can_msg.Timestamp = 0;

        return HAL_CAN_TxMessage(&gcan, &can_msg, 100);
    }
}


void CANDIAG_vRxMessageRoute(CanFrameType* pRxMessage)
{
    BaseType_t res;
	if((pRxMessage->Id == TESTER_DIAG_CAN_ID) /*|| (pRxMessage->StdId == TESTER_FUNCTION_CAN_ID)*/)
	{
		res = xQueueSendToBackFromISR(CanRxQueue,pRxMessage,NULL);
        if(res != pdTRUE)
        {
            g_i32RxErrCnt++;
        }
	}
	else if(pRxMessage->Id == TESTER_FUNCTION_CAN_ID)
	{
        /* In order to notify system that CAN is working */
        UPG_SUBSM_PAS_vCanWork();
        /* */
		//if( (get_Communication_flag() == 0) || (get_Communication_flag() == 1) )
		//{
			//CanMsgReceive(pRxMessage);   // by Zhu Jiahai, currently no functional frame need to be dealt
		//}
	}
}



void CANDIAG_vInit(void)
{
    portBASE_TYPE xReturn;
    
    CanRxQueue = xQueueCreate(CAN_RX_QUEUE_SIZE, sizeof(CanFrameType));
    
        
    xReturn = xTaskCreate(CANDIAG_vCanRxMainProcess, "CanRxTask", configMINIMAL_STACK_SIZE * 2, NULL, 4, &CanRxTaskHandle);
    if (xReturn != pdTRUE)
    {
        /* Record error */
        SYN_ERR_LOG(EM_enCreateTaskFail, EM_enErrLevelFatal);
        return;
    }

    
#if SWITCH_SEND_MAIN_STATE
    Diag_Timer_update(Diag_AHMITIM7);
#endif

    /* Temporary put hardware initialization here */
    if(((uint32_t)SYN_GET_CAN_CHANEL == (uint32_t)CANFD0)
            || ((uint32_t)SYN_GET_CAN_CHANEL == (uint32_t)CANFD1))
    {
        CANDIAG_vCanFdHwInit();
    }else if (((uint32_t)SYN_GET_CAN_CHANEL == (uint32_t)CAN0)
                || ((uint32_t)SYN_GET_CAN_CHANEL == (uint32_t)CAN1))
    {
        CANDIAG_vCanHwInit();
    }

}



void CANDIAG_vCanRxMainProcess( void * pvParameters )
{
	BaseType_t xStatus; 	
	
	for(;;)
	{	
		xStatus = xQueueReceive(CanRxQueue, (void*)&Can_Frame, portMAX_DELAY);
		if(xStatus != pdPASS)
		{
			return;
		}
		
		gf_diag_com_EXEC();									
	}
}


void HAL_CANFD_RxMsgCallback(CANFD_HandleTypeDef *hcanfd)
{
    HAL_StatusTypeDef retStatus;
    CanFrameType canFrame;

    HAL_CANFD_ClearITFlag(hcanfd, CANFD_FLAG_RIF);
    
    while((hcanfd->Instance->RCTRL_TCTRL_TCMD_CFGSTAT.value & CANFD_RSTAT) != RESET)
    {
        retStatus = HAL_CANFD_GetRxMessage_IT(hcanfd, &rx_msg);
        if(HAL_OK == retStatus)
        {
            canFrame.Id = rx_msg.StdId;
            memcpy(canFrame.data, rx_msg.Data, 8);
            CANDIAG_vRxMessageRoute(&canFrame);
        }
        else
        {
            /* Record error */
        }
    }

}

void HAL_CAN_RxMsgCallback(CAN_HandleTypeDef *hcan)
{
    HAL_StatusTypeDef retStatus;
    CanFrameType canFrame;

    retStatus = HAL_CAN_GetRxMessage_IT(hcan, &rx_msg_can);
    if(HAL_OK == retStatus)
    {
        canFrame.Id = rx_msg_can.StdId;
        memcpy(canFrame.data, rx_msg_can.Data, 8);
        CANDIAG_vRxMessageRoute(&canFrame);
    }
    else
    {
        /* Record error */
    }
}


void CANDIAG_vTest(void)
{
    uint8_t message[8];
    int32_t i;

    memset(message, 0xaa, 8);

    CANDIAG_vCanFdHwInit();

    while(1)
    {
        CAN_SendDiagMessage( 0x7CF, message, 8, 0);
        for(i = 0; i < 100000; i++);
    }
    
}

