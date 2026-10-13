#ifndef __GC9005_UART_H
#define __GC9005_UART_H

#ifdef __cplusplus
 extern "C" {
#endif
//#include "common_def.h"
//#include "gc9005_rcc.h"
#include "gc90xx.h"
#include "gc9005.h"
#include "gc90xx_hal_uart.h"

/** 
  * @brief Universal Synchronous Asynchronous Receiver Transmitter
  */
 
//typedef struct
//{
//  __IO uint16_t SR;
//  uint16_t  RESERVED0;
//  __IO uint16_t DR;
//  uint16_t  RESERVED1;
//  __IO uint16_t BRR;
//  uint16_t  RESERVED2;
//  __IO uint16_t CR1;
//  uint16_t  RESERVED3;
//  __IO uint16_t CR2;
//  uint16_t  RESERVED4;
//  __IO uint16_t CR3;
//  uint16_t  RESERVED5;
//  __IO uint16_t GTPR;
//  uint16_t  RESERVED6;
//} UART_TypeDef;


/** @addtogroup GC9005_StdPeriph_Driver
  * @{
  */

/** @addtogroup UART
  * @{
  */ 

/** @defgroup UART_Exported_Types
  * @{
  */ 

/** 
  * @brief  UART Init Structure definition  
  */ 
  




//typedef struct
//{
//  uint32_t UART_BaudRate;            /*!< This member configures the UART communication baud rate.
//                                           The baud rate is computed using the following formula:
//                                            - IntegerDivider = ((PCLKx) / (16 * (UART_InitStruct->UART_BaudRate)))
//                                            - FractionalDivider = ((IntegerDivider - ((u32) IntegerDivider)) * 16) + 0.5 */
//
//  uint16_t UART_WordLength;          /*!< Specifies the number of data bits transmitted or received in a frame.
//                                           This parameter can be a value of @ref UART_Word_Length */
//
//  uint16_t UART_StopBits;            /*!< Specifies the number of stop bits transmitted.
//                                           This parameter can be a value of @ref UART_Stop_Bits */
//
//  uint16_t UART_Parity;              /*!< Specifies the parity mode.
//                                           This parameter can be a value of @ref UART_Parity
//                                           @note When parity is enabled, the computed parity is inserted
//                                                 at the MSB position of the transmitted data (9th bit when
//                                                 the word length is set to 9 data bits; 8th bit when the
//                                                 word length is set to 8 data bits). */
//
//  uint16_t UART_Mode;                /*!< Specifies wether the Receive or Transmit mode is enabled or disabled.
//                                           This parameter can be a value of @ref UART_Mode */
//
//  uint16_t UART_HardwareFlowControl; /*!< Specifies wether the hardware flow control mode is enabled
//                                           or disabled.
//                                           This parameter can be a value of @ref UART_Hardware_Flow_Control */
//} UART_InitTypeDef;

/** 
  * @brief  UART Clock Init Structure definition  
  */ 
  
typedef struct
{

  uint16_t UART_Clock;   /*!< Specifies whether the UART clock is enabled or disabled.
                               This parameter can be a value of @ref UART_Clock */

  uint16_t UART_CPOL;    /*!< Specifies the steady state value of the serial clock.
                               This parameter can be a value of @ref UART_Clock_Polarity */

  uint16_t UART_CPHA;    /*!< Specifies the clock transition on which the bit capture is made.
                               This parameter can be a value of @ref UART_Clock_Phase */

  uint16_t UART_LastBit; /*!< Specifies whether the clock pulse corresponding to the last transmitted
                               data bit (MSB) has to be output on the SCLK pin in synchronous mode.
                               This parameter can be a value of @ref UART_Last_Bit */
} UART_ClockInitTypeDef;

/**
  * @}
  */ 

/** @defgroup UART_Exported_Constants
  * @{
  */ 
//#define UART_BASE (0x40007000)
//#define UART0_BASE (0x40007000+0x0)
//#define UART1_BASE (0x40007000+0x200)
//#define UART2_BASE (0x40007000+0x400)
//#define UART3_BASE (0x40007000+0x600)
//#define UART4_BASE (0x40007000+0x800)
//#define UART5_BASE (0x40007000+0xa00)
//#define UART0 ((UART_TypeDef*)UART0_BASE)
//#define UART1 ((UART_TypeDef*)UART1_BASE)
//#define UART2 ((UART_TypeDef*)UART2_BASE)
//#define UART3 ((UART_TypeDef*)UART3_BASE)
//#define UART4 ((UART_TypeDef*)UART4_BASE)
//#define UART5 ((UART_TypeDef*)UART5_BASE)
//
//
//#define IS_UART_ALL_PERIPH(PERIPH) (((PERIPH) == UART0) || \
//                                     ((PERIPH) == UART1) || \
//                                     ((PERIPH) == UART2) || \
//                                     ((PERIPH) == UART3) || \
//                                     ((PERIPH) == UART4)  || \
//									 ((PERIPH) == UART5))
/** @defgroup UART_Word_Length 
  * @{
  */ 
  
#define UART_WordLength_8b                  ((uint16_t)0x0000)
#define UART_WordLength_9b                  ((uint16_t)0x1000)
                                    
//#define IS_UART_WORD_LENGTH(LENGTH) (((LENGTH) == UART_WordLength_8b) || \
//                                      ((LENGTH) == UART_WordLength_9b))
/**
  * @}
  */ 

/** @defgroup UART_Stop_Bits 
  * @{
  */ 
  
#define UART_StopBits_1                     ((uint16_t)0x0000)
#define UART_StopBits_0_5                   ((uint16_t)0x1000)
#define UART_StopBits_2                     ((uint16_t)0x2000)
#define UART_StopBits_1_5                   ((uint16_t)0x3000)
//#define IS_UART_STOPBITS(STOPBITS) (((STOPBITS) == UART_StopBits_1) || \
//                                     ((STOPBITS) == UART_StopBits_0_5) || \
//                                     ((STOPBITS) == UART_StopBits_2) || \
//                                     ((STOPBITS) == UART_StopBits_1_5))
/**
  * @}
  */ 

/** @defgroup UART_Parity 
  * @{
  */ 
  
#define UART_Parity_No                      ((uint16_t)0x0000)
#define UART_Parity_Even                    ((uint16_t)0x0400)
#define UART_Parity_Odd                     ((uint16_t)0x0600) 
//#define IS_UART_PARITY(PARITY) (((PARITY) == UART_Parity_No) || \
//                                 ((PARITY) == UART_Parity_Even) || \
//                                 ((PARITY) == UART_Parity_Odd))
/**
  * @}
  */ 

/** @defgroup UART_Mode 
  * @{
  */ 
  
#define UART_Mode_Rx                        ((uint16_t)0x0004)
#define UART_Mode_Tx                        ((uint16_t)0x0008)
//#define IS_UART_MODE(MODE) ((((MODE) & (uint16_t)0xFFF3) == 0x00) && ((MODE) != (uint16_t)0x00))
/**
  * @}
  */ 

/** @defgroup UART_Hardware_Flow_Control 
  * @{
  */ 
#define UART_HardwareFlowControl_None       ((uint16_t)0x0000)
#define UART_HardwareFlowControl_RTS        ((uint16_t)0x0100)
#define UART_HardwareFlowControl_CTS        ((uint16_t)0x0200)
#define UART_HardwareFlowControl_RTS_CTS    ((uint16_t)0x0300)
//#define IS_UART_HARDWARE_FLOW_CONTROL(CONTROL)\
//                              (((CONTROL) == UART_HardwareFlowControl_None) || \
//                               ((CONTROL) == UART_HardwareFlowControl_RTS) || \
//                               ((CONTROL) == UART_HardwareFlowControl_CTS) || \
//                               ((CONTROL) == UART_HardwareFlowControl_RTS_CTS))
/**
  * @}
  */ 

/** @defgroup UART_Clock 
  * @{
  */ 
#define UART_Clock_Disable                  ((uint16_t)0x0000)
#define UART_Clock_Enable                   ((uint16_t)0x0800)
#define IS_UART_CLOCK(CLOCK) (((CLOCK) == UART_Clock_Disable) || \
                               ((CLOCK) == UART_Clock_Enable))
/**
  * @}
  */ 

/** @defgroup UART_Clock_Polarity 
  * @{
  */
  
#define UART_CPOL_Low                       ((uint16_t)0x0000)
#define UART_CPOL_High                      ((uint16_t)0x0400)
#define IS_UART_CPOL(CPOL) (((CPOL) == UART_CPOL_Low) || ((CPOL) == UART_CPOL_High))

/**
  * @}
  */ 

/** @defgroup UART_Clock_Phase
  * @{
  */

#define UART_CPHA_1Edge                     ((uint16_t)0x0000)
#define UART_CPHA_2Edge                     ((uint16_t)0x0200)
#define IS_UART_CPHA(CPHA) (((CPHA) == UART_CPHA_1Edge) || ((CPHA) == UART_CPHA_2Edge))

/**
  * @}
  */

/** @defgroup UART_Last_Bit
  * @{
  */

#define UART_LastBit_Disable                ((uint16_t)0x0000)
#define UART_LastBit_Enable                 ((uint16_t)0x0100)
#define IS_UART_LASTBIT(LASTBIT) (((LASTBIT) == UART_LastBit_Disable) || \
                                   ((LASTBIT) == UART_LastBit_Enable))
/**
  * @}
  */ 

/** @defgroup UART_Interrupt_definition 
  * @{
  */
 /*******************  Bit definition for UART_SR register  *******************/
//#define  UART_SR_PE                         ((uint16_t)0x0001)            /*!< Parity Error */
//#define  UART_SR_FE                         ((uint16_t)0x0002)            /*!< Framing Error */
//#define  UART_SR_NE                         ((uint16_t)0x0004)            /*!< Noise Error Flag */
//#define  UART_SR_ORE                        ((uint16_t)0x0008)            /*!< OverRun Error */
//#define  UART_SR_IDLE                       ((uint16_t)0x0010)            /*!< IDLE line detected */
//#define  UART_SR_RXNE                       ((uint16_t)0x0020)            /*!< Read Data Register Not Empty */
//#define  UART_SR_TC                         ((uint16_t)0x0040)            /*!< Transmission Complete */
//#define  UART_SR_TXE                        ((uint16_t)0x0080)            /*!< Transmit Data Register Empty */
//#define  UART_SR_LBD                        ((uint16_t)0x0100)            /*!< LIN Break Detection Flag */
//#define  UART_SR_CTS                        ((uint16_t)0x0200)            /*!< CTS Flag */

/*******************  Bit definition for UART_DR register  *******************/
//#define  UART_DR_DR                         ((uint16_t)0x01FF)            /*!< Data value */

/******************  Bit definition for UART_BRR register  *******************/
//#define  UART_BRR_DIV_Fraction              ((uint16_t)0x000F)            /*!< Fraction of UARTDIV */
//#define  UART_BRR_DIV_Mantissa              ((uint16_t)0xFFF0)            /*!< Mantissa of UARTDIV */

/******************  Bit definition for UART_CR1 register  *******************/
//#define  UART_CR1_SBK                       ((uint16_t)0x0001)            /*!< Send Break */
//#define  UART_CR1_RWU                       ((uint16_t)0x0002)            /*!< Receiver wakeup */
//#define  UART_CR1_RE                        ((uint16_t)0x0004)            /*!< Receiver Enable */
//#define  UART_CR1_TE                        ((uint16_t)0x0008)            /*!< Transmitter Enable */
//#define  UART_CR1_IDLEIE                    ((uint16_t)0x0010)            /*!< IDLE Interrupt Enable */
//#define  UART_CR1_RXNEIE                    ((uint16_t)0x0020)            /*!< RXNE Interrupt Enable */
//#define  UART_CR1_TCIE                      ((uint16_t)0x0040)            /*!< Transmission Complete Interrupt Enable */
//#define  UART_CR1_TXEIE                     ((uint16_t)0x0080)            /*!< PE Interrupt Enable */
//#define  UART_CR1_PEIE                      ((uint16_t)0x0100)            /*!< PE Interrupt Enable */
//#define  UART_CR1_PS                        ((uint16_t)0x0200)            /*!< Parity Selection */
//#define  UART_CR1_PCE                       ((uint16_t)0x0400)            /*!< Parity Control Enable */
//#define  UART_CR1_WAKE                      ((uint16_t)0x0800)            /*!< Wakeup method */
//#define  UART_CR1_M                         ((uint16_t)0x1000)            /*!< Word length */
//#define  UART_CR1_UE                        ((uint16_t)0x2000)            /*!< UART Enable */
//#define  UART_CR1_OVER8                     ((uint16_t)0x8000)            /*!< UART Oversmapling 8-bits */
//
///******************  Bit definition for UART_CR2 register  *******************/
//#define  UART_CR2_ADD                       ((uint16_t)0x000F)            /*!< Address of the UART node */
//#define  UART_CR2_LBDL                      ((uint16_t)0x0020)            /*!< LIN Break Detection Length */
//#define  UART_CR2_LBDIE                     ((uint16_t)0x0040)            /*!< LIN Break Detection Interrupt Enable */
//#define  UART_CR2_LBCL                      ((uint16_t)0x0100)            /*!< Last Bit Clock pulse */
//#define  UART_CR2_CPHA                      ((uint16_t)0x0200)            /*!< Clock Phase */
//#define  UART_CR2_CPOL                      ((uint16_t)0x0400)            /*!< Clock Polarity */
//#define  UART_CR2_CLKEN                     ((uint16_t)0x0800)            /*!< Clock Enable */
//
//#define  UART_CR2_STOP                      ((uint16_t)0x3000)            /*!< STOP[1:0] bits (STOP bits) */
//#define  UART_CR2_STOP_0                    ((uint16_t)0x1000)            /*!< Bit 0 */
//#define  UART_CR2_STOP_1                    ((uint16_t)0x2000)            /*!< Bit 1 */
//
//#define  UART_CR2_LINEN                     ((uint16_t)0x4000)            /*!< LIN mode enable */
//
///******************  Bit definition for UART_CR3 register  *******************/
//#define  UART_CR3_EIE                       ((uint16_t)0x0001)            /*!< Error Interrupt Enable */
//#define  UART_CR3_IREN                      ((uint16_t)0x0002)            /*!< IrDA mode Enable */
//#define  UART_CR3_IRLP                      ((uint16_t)0x0004)            /*!< IrDA Low-Power */
//#define  UART_CR3_HDSEL                     ((uint16_t)0x0008)            /*!< Half-Duplex Selection */
//#define  UART_CR3_NACK                      ((uint16_t)0x0010)            /*!< Smartcard NACK enable */
//#define  UART_CR3_SCEN                      ((uint16_t)0x0020)            /*!< Smartcard mode enable */
//#define  UART_CR3_DMAR                      ((uint16_t)0x0040)            /*!< DMA Enable Receiver */
//#define  UART_CR3_DMAT                      ((uint16_t)0x0080)            /*!< DMA Enable Transmitter */
//#define  UART_CR3_RTSE                      ((uint16_t)0x0100)            /*!< RTS Enable */
//#define  UART_CR3_CTSE                      ((uint16_t)0x0200)            /*!< CTS Enable */
//#define  UART_CR3_CTSIE                     ((uint16_t)0x0400)            /*!< CTS Interrupt Enable */
//#define  UART_CR3_ONEBIT                    ((uint16_t)0x0800)            /*!< One Bit method */
//
///******************  Bit definition for UART_GTPR register  ******************/
//#define  UART_GTPR_PSC                      ((uint16_t)0x00FF)            /*!< PSC[7:0] bits (Prescaler value) */
//#define  UART_GTPR_PSC_0                    ((uint16_t)0x0001)            /*!< Bit 0 */
//#define  UART_GTPR_PSC_1                    ((uint16_t)0x0002)            /*!< Bit 1 */
//#define  UART_GTPR_PSC_2                    ((uint16_t)0x0004)            /*!< Bit 2 */
//#define  UART_GTPR_PSC_3                    ((uint16_t)0x0008)            /*!< Bit 3 */
//#define  UART_GTPR_PSC_4                    ((uint16_t)0x0010)            /*!< Bit 4 */
//#define  UART_GTPR_PSC_5                    ((uint16_t)0x0020)            /*!< Bit 5 */
//#define  UART_GTPR_PSC_6                    ((uint16_t)0x0040)            /*!< Bit 6 */
//#define  UART_GTPR_PSC_7                    ((uint16_t)0x0080)            /*!< Bit 7 */
//
//#define  UART_GTPR_GT                       ((uint16_t)0xFF00)            /*!< Guard time value */
//
//#define UART_IT_PE                          ((uint16_t)0x0028)
//#define UART_IT_TXE                         ((uint16_t)0x0727)
//#define UART_IT_TC                          ((uint16_t)0x0626)
//#define UART_IT_RXNE                        ((uint16_t)0x0525)
//#define UART_IT_IDLE                        ((uint16_t)0x0424)
//#define UART_IT_LBD                         ((uint16_t)0x0846)
//#define UART_IT_CTS                         ((uint16_t)0x096A)
//#define UART_IT_ERR                         ((uint16_t)0x0060)
#define UART_IT_ORE                         ((uint16_t)0x0360)
#define UART_IT_NE                          ((uint16_t)0x0260)
#define UART_IT_FE                          ((uint16_t)0x0160)
#define IS_UART_CONFIG_IT(IT) (((IT) == UART_IT_PE) || ((IT) == UART_IT_TXE) || \
                               ((IT) == UART_IT_TC) || ((IT) == UART_IT_RXNE) || \
                               ((IT) == UART_IT_IDLE) || ((IT) == UART_IT_LBD) || \
                               ((IT) == UART_IT_CTS) || ((IT) == UART_IT_ERR))
#define IS_UART_GET_IT(IT) (((IT) == UART_IT_PE) || ((IT) == UART_IT_TXE) || \
                            ((IT) == UART_IT_TC) || ((IT) == UART_IT_RXNE) || \
                            ((IT) == UART_IT_IDLE) || ((IT) == UART_IT_LBD) || \
                            ((IT) == UART_IT_CTS) || ((IT) == UART_IT_ORE) || \
                            ((IT) == UART_IT_NE) || ((IT) == UART_IT_FE))
#define IS_UART_CLEAR_IT(IT) (((IT) == UART_IT_TC) || ((IT) == UART_IT_RXNE) || \
                               ((IT) == UART_IT_LBD) || ((IT) == UART_IT_CTS))
/**
  * @}
  */

/** @defgroup UART_DMA_Requests 
  * @{
  */

#define UART_DMAReq_Tx                      ((uint16_t)0x0080)
#define UART_DMAReq_Rx                      ((uint16_t)0x0040)
#define IS_UART_DMAREQ(DMAREQ) ((((DMAREQ) & (uint16_t)0xFF3F) == 0x00) && ((DMAREQ) != (uint16_t)0x00))

/**
  * @}
  */ 

/** @defgroup UART_WakeUp_methods
  * @{
  */

#define UART_WakeUp_IdleLine                ((uint16_t)0x0000)
#define UART_WakeUp_AddressMark             ((uint16_t)0x0800)
#define IS_UART_WAKEUP(WAKEUP) (((WAKEUP) == UART_WakeUp_IdleLine) || \
                                 ((WAKEUP) == UART_WakeUp_AddressMark))
/**
  * @}
  */

/** @defgroup UART_LIN_Break_Detection_Length 
  * @{
  */
  
#define UART_LINBreakDetectLength_10b      ((uint16_t)0x0000)
#define UART_LINBreakDetectLength_11b      ((uint16_t)0x0020)
#define IS_UART_LIN_BREAK_DETECT_LENGTH(LENGTH) \
                               (((LENGTH) == UART_LINBreakDetectLength_10b) || \
                                ((LENGTH) == UART_LINBreakDetectLength_11b))
/**
  * @}
  */

/** @defgroup UART_IrDA_Low_Power 
  * @{
  */

#define UART_IrDAMode_LowPower              ((uint16_t)0x0004)
#define UART_IrDAMode_Normal                ((uint16_t)0x0000)
#define IS_UART_IRDA_MODE(MODE) (((MODE) == UART_IrDAMode_LowPower) || \
                                  ((MODE) == UART_IrDAMode_Normal))
/**
  * @}
  */ 

/** @defgroup UART_Flags 
  * @{
  */

//#define UART_FLAG_CTS                       ((uint16_t)0x0200)
//#define UART_FLAG_LBD                       ((uint16_t)0x0100)
//#define UART_FLAG_TXE                       ((uint16_t)0x0080)
//#define UART_FLAG_TC                        ((uint16_t)0x0040)
//#define UART_FLAG_RXNE                      ((uint16_t)0x0020)
//#define UART_FLAG_IDLE                      ((uint16_t)0x0010)
//#define UART_FLAG_ORE                       ((uint16_t)0x0008)
//#define UART_FLAG_NE                        ((uint16_t)0x0004)
//#define UART_FLAG_FE                        ((uint16_t)0x0002)
//#define UART_FLAG_PE                        ((uint16_t)0x0001)
#define IS_UART_FLAG(FLAG) (((FLAG) == UART_FLAG_PE) || ((FLAG) == UART_FLAG_TXE) || \
                             ((FLAG) == UART_FLAG_TC) || ((FLAG) == UART_FLAG_RXNE) || \
                             ((FLAG) == UART_FLAG_IDLE) || ((FLAG) == UART_FLAG_LBD) || \
                             ((FLAG) == UART_FLAG_CTS) || ((FLAG) == UART_FLAG_ORE) || \
                             ((FLAG) == UART_FLAG_NE) || ((FLAG) == UART_FLAG_FE))
                              
#define IS_UART_CLEAR_FLAG(FLAG) ((((FLAG) & (uint16_t)0xFC9F) == 0x00) && ((FLAG) != (uint16_t)0x00))
#define IS_UART_PERIPH_FLAG(PERIPH, UART_FLAG) ((((*(uint32_t*)&(PERIPH)) != UART4_BASE) &&\
                                                  ((*(uint32_t*)&(PERIPH)) != UART5_BASE)) \
                                                  || ((UART_FLAG) != UART_FLAG_CTS)) 
//#define IS_UART_BAUDRATE(BAUDRATE) (((BAUDRATE) > 0) && ((BAUDRATE) < 0x0044AA21))
#define IS_UART_ADDRESS(ADDRESS) ((ADDRESS) <= 0xF)
#define IS_UART_DATA(DATA) ((DATA) <= 0x1FF)

/**
  * @}
  */ 

/**
  * @}
  */ 

/** @defgroup UART_Exported_Macros
  * @{
  */ 

/**
  * @}
  */ 

/** @defgroup UART_Exported_Functions
  * @{
  */

void UART_DeInit(UART_TypeDef* UARTx);
void UART_Init(UART_TypeDef* UARTx, UART_InitTypeDef* UART_InitStruct);
void UART_StructInit(UART_InitTypeDef* UART_InitStruct);
void UART_ClockInit(UART_TypeDef* UARTx, UART_ClockInitTypeDef* UART_ClockInitStruct);
void UART_ClockStructInit(UART_ClockInitTypeDef* UART_ClockInitStruct);
void UART_Cmd(UART_TypeDef* UARTx, FunctionalState NewState);
void UART_ITConfig(UART_TypeDef* UARTx, uint16_t UART_IT, FunctionalState NewState);
void UART_DMACmd(UART_TypeDef* UARTx, uint16_t UART_DMAReq, FunctionalState NewState);
void UART_SetAddress(UART_TypeDef* UARTx, uint8_t UART_Address);
void UART_WakeUpConfig(UART_TypeDef* UARTx, uint16_t UART_WakeUp);
void UART_ReceiverWakeUpCmd(UART_TypeDef* UARTx, FunctionalState NewState);
void UART_LINBreakDetectLengthConfig(UART_TypeDef* UARTx, uint16_t UART_LINBreakDetectLength);
void UART_LINCmd(UART_TypeDef* UARTx, FunctionalState NewState);
void UART_SendData(UART_TypeDef* UARTx, uint16_t Data);
void UART_SendStr(UART_TypeDef* UARTx, const char *str);
uint16_t UART_ReceiveData(UART_TypeDef* UARTx);
void UART_SendBreak(UART_TypeDef* UARTx);
void UART_SetGuardTime(UART_TypeDef* UARTx, uint8_t UART_GuardTime);
void UART_SetPrescaler(UART_TypeDef* UARTx, uint8_t UART_Prescaler);
void UART_SmartCardCmd(UART_TypeDef* UARTx, FunctionalState NewState);
void UART_SmartCardNACKCmd(UART_TypeDef* UARTx, FunctionalState NewState);
void UART_HalfDuplexCmd(UART_TypeDef* UARTx, FunctionalState NewState);
void UART_OverSampling8Cmd(UART_TypeDef* UARTx, FunctionalState NewState);
void UART_OneBitMethodCmd(UART_TypeDef* UARTx, FunctionalState NewState);
void UART_IrDAConfig(UART_TypeDef* UARTx, uint16_t UART_IrDAMode);
void UART_IrDACmd(UART_TypeDef* UARTx, FunctionalState NewState);
FlagStatus UART_GetFlagStatus(UART_TypeDef* UARTx, uint16_t UART_FLAG);
void UART_ClearFlag(UART_TypeDef* UARTx, uint16_t UART_FLAG);
ITStatus UART_GetITStatus(UART_TypeDef* UARTx, uint16_t UART_IT);
void UART_ClearITPendingBit(UART_TypeDef* UARTx, uint16_t UART_IT);

void printU32(uint32_t value);
/**
  * @}
  */ 

/**
  * @}
  */ 

/**
  * @}
  */ 
#ifdef __cplusplus
}
#endif

#endif /* __GC9005_UART_H */
