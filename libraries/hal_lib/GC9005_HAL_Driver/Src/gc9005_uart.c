
/* Includes ------------------------------------------------------------------*/
#include "gc9005_uart.h"
#include "gc9005_sdk_hal.h"
//#include "gc9005_gpio.h"

/** @addtogroup GC9005_StdPeriph_Driver
  * @{
  */

/** @defgroup UART 
  * @brief UART driver modules
  * @{
  */

/** @defgroup UART_Private_TypesDefinitions
  * @{
  */

/**
  * @}
  */

/** @defgroup UART_Private_Defines
  * @{
  */

#define CR1_UE_Set                ((uint16_t)0x2000)  /*!< UART Enable Mask */
#define CR1_UE_Reset              ((uint16_t)0xDFFF)  /*!< UART Disable Mask */

#define CR1_WAKE_Mask             ((uint16_t)0xF7FF)  /*!< UART WakeUp Method Mask */

#define CR1_RWU_Set               ((uint16_t)0x0002)  /*!< UART mute mode Enable Mask */
#define CR1_RWU_Reset             ((uint16_t)0xFFFD)  /*!< UART mute mode Enable Mask */
#define CR1_SBK_Set               ((uint16_t)0x0001)  /*!< UART Break Character send Mask */
#define CR1_CLEAR_Mask            ((uint16_t)0xE9F3)  /*!< UART CR1 Mask */
#define CR2_Address_Mask          ((uint16_t)0xFFF0)  /*!< UART address Mask */

#define CR2_LINEN_Set              ((uint16_t)0x4000)  /*!< UART LIN Enable Mask */
#define CR2_LINEN_Reset            ((uint16_t)0xBFFF)  /*!< UART LIN Disable Mask */

#define CR2_LBDL_Mask             ((uint16_t)0xFFDF)  /*!< UART LIN Break detection Mask */
#define CR2_STOP_CLEAR_Mask       ((uint16_t)0xCFFF)  /*!< UART CR2 STOP Bits Mask */
#define CR2_CLOCK_CLEAR_Mask      ((uint16_t)0xF0FF)  /*!< UART CR2 Clock Mask */

#define CR3_SCEN_Set              ((uint16_t)0x0020)  /*!< UART SC Enable Mask */
#define CR3_SCEN_Reset            ((uint16_t)0xFFDF)  /*!< UART SC Disable Mask */

#define CR3_NACK_Set              ((uint16_t)0x0010)  /*!< UART SC NACK Enable Mask */
#define CR3_NACK_Reset            ((uint16_t)0xFFEF)  /*!< UART SC NACK Disable Mask */

#define CR3_HDSEL_Set             ((uint16_t)0x0008)  /*!< UART Half-Duplex Enable Mask */
#define CR3_HDSEL_Reset           ((uint16_t)0xFFF7)  /*!< UART Half-Duplex Disable Mask */

#define CR3_IRLP_Mask             ((uint16_t)0xFFFB)  /*!< UART IrDA LowPower mode Mask */
#define CR3_CLEAR_Mask            ((uint16_t)0xFCFF)  /*!< UART CR3 Mask */

#define CR3_IREN_Set              ((uint16_t)0x0002)  /*!< UART IrDA Enable Mask */
#define CR3_IREN_Reset            ((uint16_t)0xFFFD)  /*!< UART IrDA Disable Mask */
#define GTPR_LSB_Mask             ((uint16_t)0x00FF)  /*!< Guard Time Register LSB Mask */
#define GTPR_MSB_Mask             ((uint16_t)0xFF00)  /*!< Guard Time Register MSB Mask */
#define IT_Mask                   ((uint16_t)0x001F)  /*!< UART Interrupt Mask */

/* UART OverSampling-8 Mask */
#define CR1_OVER8_Set             ((u16)0x8000)  /* UART OVER8 mode Enable Mask */
#define CR1_OVER8_Reset           ((u16)0x7FFF)  /* UART OVER8 mode Disable Mask */

/* UART One Bit Sampling Mask */
#define CR3_ONEBITE_Set           ((u16)0x0800)  /* UART ONEBITE mode Enable Mask */
#define CR3_ONEBITE_Reset         ((u16)0xF7FF)  /* UART ONEBITE mode Disable Mask */

/**
  * @}
  */

/** @defgroup UART_Private_Macros
  * @{
  */

/**
  * @}
  */

/** @defgroup UART_Private_Variables
  * @{
  */

/**
  * @}
  */

/** @defgroup UART_Private_FunctionPrototypes
  * @{
  */

/**
  * @}
  */

/** @defgroup UART_Private_Functions
  * @{
  */

/**
  * @brief  Deinitializes the UARTx peripheral registers to their default reset values.
  * @param  UARTx: Select the UART  peripheral. 
  *   This parameter can be one of the following values: 
  *      UART0, UART1, UART2, UART3, UART4 or UART5.
  * @retval None
  */
void UART_DeInit(UART_TypeDef* UARTx)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  if(UARTx == UART0)
  {
	//RCC_APB2PeriphResetCmd(RCC_APB2Periph_UART0, ENABLE);
    //RCC_APB2PeriphResetCmd(RCC_APB2Periph_UART0, DISABLE);
  }
  else if (UARTx == UART1)
  {
    //RCC_APB2PeriphResetCmd(RCC_APB2Periph_UART1, ENABLE);
    //RCC_APB2PeriphResetCmd(RCC_APB2Periph_UART1, DISABLE);
  }
  else if (UARTx == UART2)
  {
    //RCC_APB1PeriphResetCmd(RCC_APB1Periph_UART2, ENABLE);
   // RCC_APB1PeriphResetCmd(RCC_APB1Periph_UART2, DISABLE);
  }
  else if (UARTx == UART3)
  {
    //RCC_APB1PeriphResetCmd(RCC_APB1Periph_UART3, ENABLE);
    //RCC_APB1PeriphResetCmd(RCC_APB1Periph_UART3, DISABLE);
  }    
  else if (UARTx == UART4)
  {
    //RCC_APB1PeriphResetCmd(RCC_APB1Periph_UART4, ENABLE);
    //RCC_APB1PeriphResetCmd(RCC_APB1Periph_UART4, DISABLE);
  }    
  else
  {
    if (UARTx == UART5)
    { 
      //RCC_APB1PeriphResetCmd(RCC_APB1Periph_UART5, ENABLE);
      //RCC_APB1PeriphResetCmd(RCC_APB1Periph_UART5, DISABLE);
    }
  }
}

/**
  * @brief  Initializes the UARTx peripheral according to the specified
  *         parameters in the UART_InitStruct .
  * @param  UARTx: Select the UART  peripheral. 
  *   This parameter can be one of the following values:
  *    UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  UART_InitStruct: pointer to a UART_InitTypeDef structure
  *         that contains the configuration information for the specified UART 
  *         peripheral.
  * @retval None
  */
__ILM_CODE_2 void UART_Init(UART_TypeDef* UARTx, UART_InitTypeDef* UART_InitStruct)
{
  uint32_t tmpreg = 0x00, apbclock = 0x00;
  uint32_t integerdivider = 0x00;
  uint32_t fractionaldivider = 0x00;
  uint32_t usartxbase = 0;
  //RCC_ClocksTypeDef RCC_ClocksStatus;
  /* Check the parameters */
//  assert_param(IS_UART_ALL_PERIPH(UARTx));
//  assert_param(IS_UART_BAUDRATE(UART_InitStruct->BaudRate));
//  assert_param(IS_UART_WORD_LENGTH(UART_InitStruct->WordLength));
//  assert_param(IS_UART_STOPBITS(UART_InitStruct->StopBits));
//  assert_param(IS_UART_PARITY(UART_InitStruct->Parity));
//  assert_param(IS_UART_MODE(UART_InitStruct->Mode));
//  assert_param(IS_UART_HARDWARE_FLOW_CONTROL(UART_InitStruct->HwFlowCtl));
  /* The hardware flow control is available only for UART1, UART2 and UART3 */
//  if (UART_InitStruct->HwFlowCtl != UART_HWCONTROL_NONE)
//  {
//    assert_param(IS_UART_ALL_PERIPH(UARTx));
//  }

//    GPIO_InitTypeDef gpio_uart_struct;
//
//	gpio_uart_struct.schmitt_trigger = FALSE;
//	gpio_uart_struct.fast_slew_rate = FALSE;
//	gpio_uart_struct.driver_strength = 0;
//	gpio_uart_struct.interrupt_mode = EDGE_FALLING;
//	gpio_uart_struct.interrupt_enable = FALSE;
	
	/*default pins for test UART0*/
//  	if(UARTx==UART0)
//  	{
//  		/*UARTx_TX config*/
//        gpio_uart_struct.pin_number = 0;
//        gpio_uart_struct.direction_is_out = TRUE;
//        gpio_uart_struct.open_drain = FALSE;
//        gpio_uart_struct.pull_down = FALSE;
//        gpio_uart_struct.pull_up = FALSE;
//        GPIOA_Init(&gpio_uart_struct);
//        PA0_ALTF_UART0_TX;
//		/*UARTx_RX config*/
//        gpio_uart_struct.pin_number = 1;
//        gpio_uart_struct.direction_is_out = FALSE;
//        gpio_uart_struct.open_drain = FALSE;
//        gpio_uart_struct.pull_down = FALSE;
//        gpio_uart_struct.pull_up = TRUE;
//        GPIOA_Init(&gpio_uart_struct);
//		PA1_ALTF_UART0_RX;
//
//        //UART0_PA0_UART0_TX_INIT;
//        //UART0_PA1_UART0_RX_INIT;
//  	}
   

  usartxbase = (uint32_t)UARTx;


  //Enable Uart

  tmpreg = UARTx->CR1;

  tmpreg |= UART_CR1_UE;

  UARTx->CR1 = tmpreg;


/*---------------------------- UART CR2 Configuration -----------------------*/
  tmpreg = UARTx->CR2;
  /* Clear STOP[13:12] bits */
  tmpreg &= CR2_STOP_CLEAR_Mask;
  /* Configure the UART Stop Bits, Clock, CPOL, CPHA and LastBit ------------*/
  /* Set STOP[13:12] bits according to UART_StopBits value */
  tmpreg |= (uint32_t)UART_InitStruct->StopBits;
  
  /* Write to UART CR2 */
  UARTx->CR2 = (uint16_t)tmpreg;

/*---------------------------- UART CR1 Configuration -----------------------*/
  tmpreg = UARTx->CR1;
  /* Clear M, PCE, PS, TE and RE bits */
  tmpreg &= CR1_CLEAR_Mask;
  /* Configure the UART Word Length, Parity and mode ----------------------- */
  /* Set the M bits according to UART_WordLength value */
  /* Set PCE and PS bits according to UART_Parity value */
  /* Set TE and RE bits according to UART_Mode value */
  tmpreg |= (uint32_t)UART_InitStruct->WordLength | UART_InitStruct->Parity |
            UART_InitStruct->Mode;
  /* Write to UART CR1 */
  UARTx->CR1 = (uint16_t)tmpreg;

/*---------------------------- UART CR3 Configuration -----------------------*/  
  tmpreg = UARTx->CR3;
  /* Clear CTSE and RTSE bits */
  tmpreg &= CR3_CLEAR_Mask;
  /* Configure the UART HFC -------------------------------------------------*/
  /* Set CTSE and RTSE bits according to UART_HardwareFlowControl value */
  tmpreg |= UART_InitStruct->HwFlowCtl;
  /* Write to UART CR3 */
  UARTx->CR3 = (uint16_t)tmpreg;

/*---------------------------- UART BRR Configuration -----------------------*/
  /* Configure the UART Baud Rate -------------------------------------------*/
  //RCC_GetClocksFreq(&RCC_ClocksStatus);

//  apbclock = RCC_GetApbClock();
  apbclock = 48000000;
  /* Determine the integer part */
  if ((UARTx->CR1 & CR1_OVER8_Set) != 0)
  {
    /* Integer part computing in case Oversampling mode is 8 Samples */
    integerdivider = ((25 * apbclock) / (2 * (UART_InitStruct->BaudRate)));
  }
  else /* if ((UARTx->CR1 & CR1_OVER8_Set) == 0) */
  {
    /* Integer part computing in case Oversampling mode is 16 Samples */
    integerdivider = ((25 * apbclock) / (4 * (UART_InitStruct->BaudRate)));
  }
  tmpreg = (integerdivider / 100) << 4;

  /* Determine the fractional part */
  fractionaldivider = integerdivider - (100 * (tmpreg >> 4));

  /* Implement the fractional part in the register */
  if ((UARTx->CR1 & CR1_OVER8_Set) != 0)
  {
    tmpreg |= ((((fractionaldivider * 8) + 50) / 100)) & ((uint8_t)0x07);
  }
  else /* if ((UARTx->CR1 & CR1_OVER8_Set) == 0) */
  {
    tmpreg |= ((((fractionaldivider * 16) + 50) / 100)) & ((uint8_t)0x0F);
  }
  
  /* Write to UART BRR */
  UARTx->BRR = (uint16_t)tmpreg;

  //Enable Uart

  tmpreg = UARTx->CR1;

  tmpreg |= UART_CR1_UE;

  UARTx->CR1 = tmpreg;
}

/**
  * @brief  Fills each UART_InitStruct member with its default value.
  * @param  UART_InitStruct: pointer to a UART_InitTypeDef structure
  *         which will be initialized.
  * @retval None
  */
__ILM_CODE_2 void UART_StructInit(UART_InitTypeDef* UART_InitStruct)
{
  /* UART_InitStruct members default value */
  UART_InitStruct->BaudRate = 115200;
  UART_InitStruct->WordLength = UART_WordLength_8b;
  UART_InitStruct->StopBits = UART_StopBits_1;
  UART_InitStruct->Parity = UART_Parity_No ;
  UART_InitStruct->Mode = UART_Mode_Rx | UART_Mode_Tx;
  UART_InitStruct->HwFlowCtl = UART_HardwareFlowControl_None;
}

/**
  * @brief  Initializes the UARTx peripheral Clock according to the 
  *          specified parameters in the UART_ClockInitStruct .
  * @param  UARTx: where x can be 0-5 to select the UART peripheral.
  * @param  UART_ClockInitStruct: pointer to a UART_ClockInitTypeDef
  *         structure that contains the configuration information for the specified 
  *         UART peripheral.  
  * @retval None
  */
void UART_ClockInit(UART_TypeDef* UARTx, UART_ClockInitTypeDef* UART_ClockInitStruct)
{
  uint32_t tmpreg = 0x00;
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_UART_CLOCK(UART_ClockInitStruct->UART_Clock));
  assert_param(IS_UART_CPOL(UART_ClockInitStruct->UART_CPOL));
  assert_param(IS_UART_CPHA(UART_ClockInitStruct->UART_CPHA));
  assert_param(IS_UART_LASTBIT(UART_ClockInitStruct->UART_LastBit));
  
/*---------------------------- UART CR2 Configuration -----------------------*/
  tmpreg = UARTx->CR2;
  /* Clear CLKEN, CPOL, CPHA and LBCL bits */
  tmpreg &= CR2_CLOCK_CLEAR_Mask;
  /* Configure the UART Clock, CPOL, CPHA and LastBit ------------*/
  /* Set CLKEN bit according to UART_Clock value */
  /* Set CPOL bit according to UART_CPOL value */
  /* Set CPHA bit according to UART_CPHA value */
  /* Set LBCL bit according to UART_LastBit value */
  tmpreg |= (uint32_t)UART_ClockInitStruct->UART_Clock | UART_ClockInitStruct->UART_CPOL | 
                 UART_ClockInitStruct->UART_CPHA | UART_ClockInitStruct->UART_LastBit;
  /* Write to UART CR2 */
  UARTx->CR2 = (uint16_t)tmpreg;
}

/**
  * @brief  Fills each UART_ClockInitStruct member with its default value.
  * @param  UART_ClockInitStruct: pointer to a UART_ClockInitTypeDef
  *         structure which will be initialized.
  * @retval None
  */
void UART_ClockStructInit(UART_ClockInitTypeDef* UART_ClockInitStruct)
{
  /* UART_ClockInitStruct members default value */
  UART_ClockInitStruct->UART_Clock = UART_Clock_Disable;
  UART_ClockInitStruct->UART_CPOL = UART_CPOL_Low;
  UART_ClockInitStruct->UART_CPHA = UART_CPHA_1Edge;
  UART_ClockInitStruct->UART_LastBit = UART_LastBit_Disable;
}

/**
  * @brief  Enables or disables the specified UART peripheral.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *         This parameter can be one of the following values:
  *          UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  NewState: new state of the UARTx peripheral.
  *         This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void UART_Cmd(UART_TypeDef* UARTx, FunctionalState NewState)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_FUNCTIONAL_STATE(NewState));
  
  if (NewState != DISABLE)
  {
    /* Enable the selected UART by setting the UE bit in the CR1 register */
    UARTx->CR1 |= CR1_UE_Set;
  }
  else
  {
    /* Disable the selected UART by clearing the UE bit in the CR1 register */
    UARTx->CR1 &= CR1_UE_Reset;
  }
}

/**
  * @brief  Enables or disables the specified UART interrupts.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *   UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  UART_IT: specifies the UART interrupt sources to be enabled or disabled.
  *   This parameter can be one of the following values:
  *     @arg UART_IT_CTS:  CTS change interrupt 
  *     @arg UART_IT_LBD:  LIN Break detection interrupt
  *     @arg UART_IT_TXE:  Transmit Data Register empty interrupt
  *     @arg UART_IT_TC:   Transmission complete interrupt
  *     @arg UART_IT_RXNE: Receive Data register not empty interrupt
  *     @arg UART_IT_IDLE: Idle line detection interrupt
  *     @arg UART_IT_PE:   Parity Error interrupt
  *     @arg UART_IT_ERR:  Error interrupt(Frame error, noise error, overrun error)
  * @param  NewState: new state of the specified UARTx interrupts.
  *   This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void UART_ITConfig(UART_TypeDef* UARTx, uint16_t UART_IT, FunctionalState NewState)
{
  uint32_t usartreg = 0x00, itpos = 0x00, itmask = 0x00;
  uint32_t usartxbase = 0x00;
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_UART_CONFIG_IT(UART_IT));
  assert_param(IS_FUNCTIONAL_STATE(NewState));
  if (UART_IT == UART_IT_CTS)
  {
    assert_param(IS_UART_ALL_PERIPH(UARTx));
  }   
  
  usartxbase = (uint32_t)UARTx;

  /* Get the UART register index */
  usartreg = (((uint8_t)UART_IT) >> 0x05);

  /* Get the interrupt position */
  itpos = UART_IT & IT_Mask;
  itmask = (((uint32_t)0x01) << itpos);
    
  if (usartreg == 0x01) /* The IT is in CR1 register */
  {
    usartxbase += 0x0C;
  }
  else if (usartreg == 0x02) /* The IT is in CR2 register */
  {
    usartxbase += 0x10;
  }
  else /* The IT is in CR3 register */
  {
    usartxbase += 0x14; 
  }
  if (NewState != DISABLE)
  {
    *(__IO uint32_t*)usartxbase  |= itmask;
  }
  else
  {
    *(__IO uint32_t*)usartxbase &= ~itmask;
  }
}

/**
  * @brief  Enables or disables the UART’s DMA interface.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *   UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  UART_DMAReq: specifies the DMA request.
  *   This parameter can be any combination of the following values:
  *     @arg UART_DMAReq_Tx: UART DMA transmit request
  *     @arg UART_DMAReq_Rx: UART DMA receive request
  * @param  NewState: new state of the DMA Request sources.
  *   This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void UART_DMACmd(UART_TypeDef* UARTx, uint16_t UART_DMAReq, FunctionalState NewState)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_UART_DMAREQ(UART_DMAReq));  
  assert_param(IS_FUNCTIONAL_STATE(NewState)); 
  if (NewState != DISABLE)
  {
    /* Enable the DMA transfer for selected requests by setting the DMAT and/or
       DMAR bits in the UART CR3 register */
    UARTx->CR3 |= UART_DMAReq;
  }
  else
  {
    /* Disable the DMA transfer for selected requests by clearing the DMAT and/or
       DMAR bits in the UART CR3 register */
    UARTx->CR3 &= (uint16_t)~UART_DMAReq;
  }
}

/**
  * @brief  Sets the address of the UART node.
  * @param  UARTx: Select the UART  peripheral. 
  *   This parameter can be one of the following values:
  *  UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  UART_Address: Indicates the address of the UART node.
  * @retval None
  */
void UART_SetAddress(UART_TypeDef* UARTx, uint8_t UART_Address)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_UART_ADDRESS(UART_Address)); 
    
  /* Clear the UART address */
  UARTx->CR2 &= CR2_Address_Mask;
  /* Set the UART address node */
  UARTx->CR2 |= UART_Address;
}

/**
  * @brief  Selects the UART WakeUp method.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *  UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  UART_WakeUp: specifies the UART wakeup method.
  *   This parameter can be one of the following values:
  *     @arg UART_WakeUp_IdleLine: WakeUp by an idle line detection
  *     @arg UART_WakeUp_AddressMark: WakeUp by an address mark
  * @retval None
  */
void UART_WakeUpConfig(UART_TypeDef* UARTx, uint16_t UART_WakeUp)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_UART_WAKEUP(UART_WakeUp));
  
  UARTx->CR1 &= CR1_WAKE_Mask;
  UARTx->CR1 |= UART_WakeUp;
}

/**
  * @brief  Determines if the UART is in mute mode or not.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *   UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  NewState: new state of the UART mute mode.
  *   This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void UART_ReceiverWakeUpCmd(UART_TypeDef* UARTx, FunctionalState NewState)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_FUNCTIONAL_STATE(NewState)); 
  
  if (NewState != DISABLE)
  {
    /* Enable the UART mute mode  by setting the RWU bit in the CR1 register */
    UARTx->CR1 |= CR1_RWU_Set;
  }
  else
  {
    /* Disable the UART mute mode by clearing the RWU bit in the CR1 register */
    UARTx->CR1 &= CR1_RWU_Reset;
  }
}

/**
  * @brief  Sets the UART LIN Break detection length.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *   UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  UART_LINBreakDetectLength: specifies the LIN break detection length.
  *   This parameter can be one of the following values:
  *     @arg UART_LINBreakDetectLength_10b: 10-bit break detection
  *     @arg UART_LINBreakDetectLength_11b: 11-bit break detection
  * @retval None
  */
void UART_LINBreakDetectLengthConfig(UART_TypeDef* UARTx, uint16_t UART_LINBreakDetectLength)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_UART_LIN_BREAK_DETECT_LENGTH(UART_LINBreakDetectLength));
  
  UARTx->CR2 &= CR2_LBDL_Mask;
  UARTx->CR2 |= UART_LINBreakDetectLength;  
}

/**
  * @brief  Enables or disables the UART’s LIN mode.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *   UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  NewState: new state of the UART LIN mode.
  *   This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void UART_LINCmd(UART_TypeDef* UARTx, FunctionalState NewState)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_FUNCTIONAL_STATE(NewState));
  
  if (NewState != DISABLE)
  {
    /* Enable the LIN mode by setting the LINEN bit in the CR2 register */
    UARTx->CR2 |= CR2_LINEN_Set;
  }
  else
  {
    /* Disable the LIN mode by clearing the LINEN bit in the CR2 register */
    UARTx->CR2 &= CR2_LINEN_Reset;
  }
}

/**
  * @brief  Transmits single data through the UARTx peripheral.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *    UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  Data: the data to transmit.
  * @retval None
  */
__ILM_CODE_2 void UART_SendData(UART_TypeDef* UARTx, uint16_t Data)
{
#if defined(CPU0_BOOTLOADER)
#if defined(CPU0_BOOTLOADER_NO_LOG)
    return ;
#endif
  /* Check the parameters */
//  assert_param(IS_UART_ALL_PERIPH(UARTx));
//  assert_param(IS_UART_DATA(Data));
  while(UART_GetFlagStatus(UARTx,UART_FLAG_TXE)==RESET);
  /* Transmit Data */
  UARTx->DR = (Data & (uint16_t)0x01FF);
#endif
}

/**
  * @brief  Transmits string through the UARTx peripheral.
  * @param  UARTx: Select the UART or the UART peripheral.
  *   This parameter can be one of the following values:
  *    UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  str: the string to transmit.
  * @retval None
  */
void UART_SendStr(UART_TypeDef* UARTx, const char *str)
{
    if(NULL == str) return;

    for(int i=0; str[i] != '\0'; i++)
    {
        UART_SendData(UARTx, str[i]);
    }
}

/**
  * @brief  Returns the most recent received data by the UARTx peripheral.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *    UART0, UART1, UART2, UART3, UART4 or UART5.
  * @retval The received data.
  */
uint16_t UART_ReceiveData(UART_TypeDef* UARTx)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  while(UART_GetFlagStatus(UARTx,UART_FLAG_RXNE)==RESET)
      ;
  /* Receive Data */
  return (uint16_t)(UARTx->DR & (uint16_t)0x01FF);
}

/**
  * @brief  Transmits break characters.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *    UART0, UART1, UART2, UART3, UART4 or UART5.
  * @retval None
  */
void UART_SendBreak(UART_TypeDef* UARTx)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  
  /* Send break characters */
  UARTx->CR1 |= CR1_SBK_Set;
}

/**
  * @brief  Sets the specified UART guard time.
  * @param  UARTx: where x can be 0-5 to select the UART peripheral.
  * @param  UART_GuardTime: specifies the guard time.
  * @retval None
  */
void UART_SetGuardTime(UART_TypeDef* UARTx, uint8_t UART_GuardTime)
{    
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  
  /* Clear the UART Guard time */
  UARTx->GTPR &= GTPR_LSB_Mask;
  /* Set the UART guard time */
  UARTx->GTPR |= (uint16_t)((uint16_t)UART_GuardTime << 0x08);
}

/**
  * @brief  Sets the system clock prescaler.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *    UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  UART_Prescaler: specifies the prescaler clock.  
  * @retval None
  */
void UART_SetPrescaler(UART_TypeDef* UARTx, uint8_t UART_Prescaler)
{ 
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  
  /* Clear the UART prescaler */
  UARTx->GTPR &= GTPR_MSB_Mask;
  /* Set the UART prescaler */
  UARTx->GTPR |= UART_Prescaler;
}

/**
  * @brief  Enables or disables the UART’s Smart Card mode.
  * @param  UARTx: where x can be 1-5 to select the UART peripheral.
  * @param  NewState: new state of the Smart Card mode.
  *   This parameter can be: ENABLE or DISABLE.     
  * @retval None
  */
void UART_SmartCardCmd(UART_TypeDef* UARTx, FunctionalState NewState)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_FUNCTIONAL_STATE(NewState));
  if (NewState != DISABLE)
  {
    /* Enable the SC mode by setting the SCEN bit in the CR3 register */
    UARTx->CR3 |= CR3_SCEN_Set;
  }
  else
  {
    /* Disable the SC mode by clearing the SCEN bit in the CR3 register */
    UARTx->CR3 &= CR3_SCEN_Reset;
  }
}

/**
  * @brief  Enables or disables NACK transmission.
  * @param  UARTx: where x can be 1-5 to select the UART peripheral. 
  * @param  NewState: new state of the NACK transmission.
  *   This parameter can be: ENABLE or DISABLE.  
  * @retval None
  */
void UART_SmartCardNACKCmd(UART_TypeDef* UARTx, FunctionalState NewState)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));  
  assert_param(IS_FUNCTIONAL_STATE(NewState));
  if (NewState != DISABLE)
  {
    /* Enable the NACK transmission by setting the NACK bit in the CR3 register */
    UARTx->CR3 |= CR3_NACK_Set;
  }
  else
  {
    /* Disable the NACK transmission by clearing the NACK bit in the CR3 register */
    UARTx->CR3 &= CR3_NACK_Reset;
  }
}

/**
  * @brief  Enables or disables the UART’s Half Duplex communication.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *   UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  NewState: new state of the UART Communication.
  *   This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void UART_HalfDuplexCmd(UART_TypeDef* UARTx, FunctionalState NewState)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_FUNCTIONAL_STATE(NewState));
  
  if (NewState != DISABLE)
  {
    /* Enable the Half-Duplex mode by setting the HDSEL bit in the CR3 register */
    UARTx->CR3 |= CR3_HDSEL_Set;
  }
  else
  {
    /* Disable the Half-Duplex mode by clearing the HDSEL bit in the CR3 register */
    UARTx->CR3 &= CR3_HDSEL_Reset;
  }
}


/**
  * @brief  Enables or disables the UART's 8x oversampling mode.
  * @param  UARTx: Select the UART or the UART peripheral.
  *   This parameter can be one of the following values:
  *   UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  NewState: new state of the UART one bit sampling method.
  *   This parameter can be: ENABLE or DISABLE.
  * @note
  *     This function has to be called before calling UART_Init()
  *     function in order to have correct baudrate Divider value.   
  * @retval None
  */
void UART_OverSampling8Cmd(UART_TypeDef* UARTx, FunctionalState NewState)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_FUNCTIONAL_STATE(NewState));
  
  if (NewState != DISABLE)
  {
    /* Enable the 8x Oversampling mode by setting the OVER8 bit in the CR1 register */
    UARTx->CR1 |= CR1_OVER8_Set;
  }
  else
  {
    /* Disable the 8x Oversampling mode by clearing the OVER8 bit in the CR1 register */
    UARTx->CR1 &= CR1_OVER8_Reset;
  }
}

/**
  * @brief  Enables or disables the UART's one bit sampling method.
  * @param  UARTx: Select the UART or the UART peripheral.
  *   This parameter can be one of the following values:
  *   UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  NewState: new state of the UART one bit sampling method.
  *   This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void UART_OneBitMethodCmd(UART_TypeDef* UARTx, FunctionalState NewState)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_FUNCTIONAL_STATE(NewState));
  
  if (NewState != DISABLE)
  {
    /* Enable the one bit method by setting the ONEBITE bit in the CR3 register */
    UARTx->CR3 |= CR3_ONEBITE_Set;
  }
  else
  {
    /* Disable tthe one bit method by clearing the ONEBITE bit in the CR3 register */
    UARTx->CR3 &= CR3_ONEBITE_Reset;
  }
}

/**
  * @brief  Configures the UART's IrDA interface.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *   UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  UART_IrDAMode: specifies the IrDA mode.
  *   This parameter can be one of the following values:
  *     @arg UART_IrDAMode_LowPower
  *     @arg UART_IrDAMode_Normal
  * @retval None
  */
void UART_IrDAConfig(UART_TypeDef* UARTx, uint16_t UART_IrDAMode)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_UART_IRDA_MODE(UART_IrDAMode));
    
  UARTx->CR3 &= CR3_IRLP_Mask;
  UARTx->CR3 |= UART_IrDAMode;
}

/**
  * @brief  Enables or disables the UART's IrDA interface.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *   UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  NewState: new state of the IrDA mode.
  *   This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void UART_IrDACmd(UART_TypeDef* UARTx, FunctionalState NewState)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_FUNCTIONAL_STATE(NewState));
    
  if (NewState != DISABLE)
  {
    /* Enable the IrDA mode by setting the IREN bit in the CR3 register */
    UARTx->CR3 |= CR3_IREN_Set;
  }
  else
  {
    /* Disable the IrDA mode by clearing the IREN bit in the CR3 register */
    UARTx->CR3 &= CR3_IREN_Reset;
  }
}

/**
  * @brief  Checks whether the specified UART flag is set or not.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *    UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  UART_FLAG: specifies the flag to check.
  *   This parameter can be one of the following values:
  *     @arg UART_FLAG_CTS:  CTS Change flag 
  *     @arg UART_FLAG_LBD:  LIN Break detection flag
  *     @arg UART_FLAG_TXE:  Transmit data register empty flag
  *     @arg UART_FLAG_TC:   Transmission Complete flag
  *     @arg UART_FLAG_RXNE: Receive data register not empty flag
  *     @arg UART_FLAG_IDLE: Idle Line detection flag
  *     @arg UART_FLAG_ORE:  OverRun Error flag
  *     @arg UART_FLAG_NE:   Noise Error flag
  *     @arg UART_FLAG_FE:   Framing Error flag
  *     @arg UART_FLAG_PE:   Parity Error flag
  * @retval The new state of UART_FLAG (SET or RESET).
  */
__ILM_CODE_2 FlagStatus UART_GetFlagStatus(UART_TypeDef* UARTx, uint16_t UART_FLAG)
{
  FlagStatus bitstatus = RESET;
  /* Check the parameters */
//  assert_param(IS_UART_ALL_PERIPH(UARTx));
//  assert_param(IS_UART_FLAG(UART_FLAG));
//  if (UART_FLAG == UART_FLAG_CTS)
//  {
//    assert_param(IS_UART_ALL_PERIPH(UARTx));
//  }
  
  if ((UARTx->SR & UART_FLAG) != (uint16_t)RESET)
  {
    bitstatus = SET;
  }
  else
  {
    bitstatus = RESET;
  }
  return bitstatus;
}

/**
  * @brief  Clears the UARTx's pending flags.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *    UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  UART_FLAG: specifies the flag to clear.
  *   This parameter can be any combination of the following values:
  *     @arg UART_FLAG_CTS:  CTS Change flag .
  *     @arg UART_FLAG_LBD:  LIN Break detection flag.
  *     @arg UART_FLAG_TC:   Transmission Complete flag.
  *     @arg UART_FLAG_RXNE: Receive data register not empty flag.
  *   
  * @note
  *   - PE (Parity error), FE (Framing error), NE (Noise error), ORE (OverRun 
  *     error) and IDLE (Idle line detected) flags are cleared by software 
  *     sequence: a read operation to UART_SR register (UART_GetFlagStatus()) 
  *     followed by a read operation to UART_DR register (UART_ReceiveData()).
  *   - RXNE flag can be also cleared by a read to the UART_DR register 
  *     (UART_ReceiveData()).
  *   - TC flag can be also cleared by software sequence: a read operation to 
  *     UART_SR register (UART_GetFlagStatus()) followed by a write operation
  *     to UART_DR register (UART_SendData()).
  *   - TXE flag is cleared only by a write to the UART_DR register 
  *     (UART_SendData()).
  * @retval None
  */
void UART_ClearFlag(UART_TypeDef* UARTx, uint16_t UART_FLAG)
{
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_UART_CLEAR_FLAG(UART_FLAG));
  if ((UART_FLAG & UART_FLAG_CTS) == UART_FLAG_CTS)
  {
    assert_param(IS_UART_ALL_PERIPH(UARTx));
  } 
   
  UARTx->SR = (uint16_t)~UART_FLAG;
}

/**
  * @brief  Checks whether the specified UART interrupt has occurred or not.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *    UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  UART_IT: specifies the UART interrupt source to check.
  *   This parameter can be one of the following values:
  *     @arg UART_IT_CTS:  CTS change interrupt 
  *     @arg UART_IT_LBD:  LIN Break detection interrupt
  *     @arg UART_IT_TXE:  Tansmit Data Register empty interrupt
  *     @arg UART_IT_TC:   Transmission complete interrupt
  *     @arg UART_IT_RXNE: Receive Data register not empty interrupt
  *     @arg UART_IT_IDLE: Idle line detection interrupt
  *     @arg UART_IT_ORE:  OverRun Error interrupt
  *     @arg UART_IT_NE:   Noise Error interrupt
  *     @arg UART_IT_FE:   Framing Error interrupt
  *     @arg UART_IT_PE:   Parity Error interrupt
  * @retval The new state of UART_IT (SET or RESET).
  */
ITStatus UART_GetITStatus(UART_TypeDef* UARTx, uint16_t UART_IT)
{
  uint32_t bitpos = 0x00, itmask = 0x00, usartreg = 0x00;
  ITStatus bitstatus = RESET;
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_UART_GET_IT(UART_IT));
  if (UART_IT == UART_IT_CTS)
  {
    assert_param(IS_UART_ALL_PERIPH(UARTx));
  }   
  
  /* Get the UART register index */
  usartreg = (((uint8_t)UART_IT) >> 0x05);
  /* Get the interrupt position */
  itmask = UART_IT & IT_Mask;
  itmask = (uint32_t)0x01 << itmask;
  
  if (usartreg == 0x01) /* The IT  is in CR1 register */
  {
    itmask &= UARTx->CR1;
  }
  else if (usartreg == 0x02) /* The IT  is in CR2 register */
  {
    itmask &= UARTx->CR2;
  }
  else /* The IT  is in CR3 register */
  {
    itmask &= UARTx->CR3;
  }
  
  bitpos = UART_IT >> 0x08;
  bitpos = (uint32_t)0x01 << bitpos;
  bitpos &= UARTx->SR;
  if ((itmask != (uint16_t)RESET)&&(bitpos != (uint16_t)RESET))
  {
    bitstatus = SET;
  }
  else
  {
    bitstatus = RESET;
  }
  
  return bitstatus;  
}

/**
  * @brief  Clears the UARTx's interrupt pending bits.
  * @param  UARTx: Select the UART or the UART peripheral. 
  *   This parameter can be one of the following values:
  *    UART0, UART1, UART2, UART3, UART4 or UART5.
  * @param  UART_IT: specifies the interrupt pending bit to clear.
  *   This parameter can be one of the following values:
  *     @arg UART_IT_CTS:  CTS change interrupt 
  *     @arg UART_IT_LBD:  LIN Break detection interrupt
  *     @arg UART_IT_TC:   Transmission complete interrupt. 
  *     @arg UART_IT_RXNE: Receive Data register not empty interrupt.
  *   
  * @note
  *   - PE (Parity error), FE (Framing error), NE (Noise error), ORE (OverRun 
  *     error) and IDLE (Idle line detected) pending bits are cleared by 
  *     software sequence: a read operation to UART_SR register 
  *     (UART_GetITStatus()) followed by a read operation to UART_DR register 
  *     (UART_ReceiveData()).
  *   - RXNE pending bit can be also cleared by a read to the UART_DR register 
  *     (UART_ReceiveData()).
  *   - TC pending bit can be also cleared by software sequence: a read 
  *     operation to UART_SR register (UART_GetITStatus()) followed by a write 
  *     operation to UART_DR register (UART_SendData()).
  *   - TXE pending bit is cleared only by a write to the UART_DR register 
  *     (UART_SendData()).
  * @retval None
  */
void UART_ClearITPendingBit(UART_TypeDef* UARTx, uint16_t UART_IT)
{
  uint16_t bitpos = 0x00, itmask = 0x00;
  /* Check the parameters */
  assert_param(IS_UART_ALL_PERIPH(UARTx));
  assert_param(IS_UART_CLEAR_IT(UART_IT));
  if (UART_IT == UART_IT_CTS)
  {
    assert_param(IS_UART_ALL_PERIPH(UARTx));
  }   
  
  bitpos = UART_IT >> 0x08;
  itmask = ((uint16_t)0x01 << (uint16_t)bitpos);
  UARTx->SR = (uint16_t)~itmask;
}


__ILM_CODE_2 void printU32(uint32_t value)
{
    uint32_t i = 0;
    uint32_t tempvalue = 0;
    uint8_t temp = 0;

    UART_SendData(SOC_DEBUG_UART, '0');
    UART_SendData(SOC_DEBUG_UART, 'x');
    for(i = 0; i < 8; i++)
    {
        tempvalue = value & 0xF0000000;
        tempvalue >>= 28;
        temp = tempvalue & 0xF;
        if(temp <= 9)
        {
            temp += '0';
        }
        else
        {
            temp += 55;
        }
        UART_SendData(SOC_DEBUG_UART, temp);

        value <<= 4;
    }
    UART_SendData(SOC_DEBUG_UART, ' ');

}
/**
  * @}
  */

/**
  * @}
  */

/**
  * @}
  */

/******************* (C) COPYRIGHT 2011 STMicroelectronics *****END OF FILE****/
