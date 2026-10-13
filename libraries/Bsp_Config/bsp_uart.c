/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-06-12     huyt       the first version
 */
#include <gc90xx_hal.h>

#ifdef BSP_CONFIG_UART



#ifdef BSP_CONFIG_UART0_MODE_ASYNC
static UART_HandleTypeDef huart0;
UART_HandleTypeDef *BSP_get_uart0_handle(void)
{
    return &huart0;
}
#endif /* BSP_CONFIG_UART0_MODE_ASYNC */

#ifdef BSP_CONFIG_UART1_MODE_ASYNC
static UART_HandleTypeDef huart1;
UART_HandleTypeDef *BSP_get_uart1_handle(void)
{
    return &huart1;
}
#endif /* BSP_CONFIG_UART1_MODE_ASYNC */

#ifdef BSP_CONFIG_UART2_MODE_ASYNC
static UART_HandleTypeDef huart2;
UART_HandleTypeDef *BSP_get_uart2_handle(void)
{
    return &huart2;
}
#endif /* BSP_CONFIG_UART2_MODE_ASYNC */

#ifdef BSP_CONFIG_UART3_MODE_ASYNC
static UART_HandleTypeDef huart3;
UART_HandleTypeDef *BSP_get_uart3_handle(void)
{
    return &huart3;
}
#endif /* BSP_CONFIG_UART3_MODE_ASYNC */

#ifdef BSP_CONFIG_UART4_MODE_ASYNC
static UART_HandleTypeDef huart4;
UART_HandleTypeDef *BSP_get_uart4_handle(void)
{
    return &huart4;
}
#endif /* BSP_CONFIG_UART4_MODE_ASYNC */

#ifdef BSP_CONFIG_UART5_MODE_ASYNC
static UART_HandleTypeDef huart5;
UART_HandleTypeDef *BSP_get_uart5_handle(void)
{
    return &huart5;
}
#endif /* BSP_CONFIG_UART5_MODE_ASYNC */


static void BSP_HAL_UART_MspInitCallback(UART_HandleTypeDef *huart)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
#if(defined BSP_CONFIG_CHIP_GC9002)
#ifdef BSP_CONFIG_UART0_MODE_ASYNC
    if (huart == &huart0) {
#if(defined BSP_CONFIG_UART0_PIN_GROUP_PA0_PA1)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART0_PIN_GROUP_PB2_PB3)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF2;
        GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART0_PIN_GROUP_PB14_PB15)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_14 | GPIO_PIN_15;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif
    }
#endif /* BSP_CONFIG_UART0_MODE_ASYNC */

#ifdef BSP_CONFIG_UART1_MODE_ASYNC
    if (huart == &huart1) {
#if(defined BSP_CONFIG_UART1_PIN_GROUP_PA2_PA3_BK)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART1_PIN_GROUP_PB0_PB1)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF2;
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART1_PIN_GROUP_PB6_PB7)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif
    }
#endif /* BSP_CONFIG_UART1_MODE_ASYNC */

#ifdef BSP_CONFIG_UART2_MODE_ASYNC
    if (huart == &huart2) {
#if(defined BSP_CONFIG_UART2_PIN_GROUP_PA4_PA5)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART2_PIN_GROUP_PB15_PB16)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF2;
        GPIO_InitStruct.Pin = GPIO_PIN_15 | GPIO_PIN_16;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART2_PIN_GROUP_PB8_PB9)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif
    }
#endif /* BSP_CONFIG_UART2_MODE_ASYNC */

#elif(defined BSP_CONFIG_CHIP_GC9005)
#ifdef BSP_CONFIG_UART0_MODE_ASYNC
    if (huart == &huart0) {
#if(defined BSP_CONFIG_UART0_PIN_GROUP_PA0_PA1)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART0_PIN_GROUP_PC6_PC7)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART0_PIN_GROUP_PB2_PB3)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif
    }
#endif /* BSP_CONFIG_UART0_MODE_ASYNC */

#ifdef BSP_CONFIG_UART1_MODE_ASYNC
    if (huart == &huart1) {
#if(defined BSP_CONFIG_UART1_PIN_GROUP_PA2_PA3)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART1_PIN_GROUP_PC11_PC12)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_11 | GPIO_PIN_12;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART1_PIN_GROUP_PB4_PB5)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif
    }
#endif /* BSP_CONFIG_UART1_MODE_ASYNC */

#ifdef BSP_CONFIG_UART2_MODE_ASYNC
    if (huart == &huart2) {
#if(defined BSP_CONFIG_UART2_PIN_GROUP_PC20_PC21)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_20 | GPIO_PIN_21;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART2_PIN_GROUP_PB10_PB11)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_10 | GPIO_PIN_11;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif
    }
#endif /* BSP_CONFIG_UART2_MODE_ASYNC */

#ifdef BSP_CONFIG_UART3_MODE_ASYNC
    if (huart == &huart3) {
#if(defined BSP_CONFIG_UART3_PIN_GROUP_PC25_PC26)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_25 | GPIO_PIN_26;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART3_PIN_GROUP_PB12_PB13)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_12 | GPIO_PIN_13;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif
    }
#endif /* BSP_CONFIG_UART3_MODE_ASYNC */

#ifdef BSP_CONFIG_UART4_MODE_ASYNC
    if (huart == &huart4) {
#if(defined BSP_CONFIG_UART4_PIN_GROUP_PB4_PB5)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_25 | GPIO_PIN_26;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART4_PIN_GROUP_PB20_PB21)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_20 | GPIO_PIN_21;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif
    }
#endif /* BSP_CONFIG_UART4_MODE_ASYNC */

#ifdef BSP_CONFIG_UART5_MODE_ASYNC
    if (huart == &huart5) {
#if(defined BSP_CONFIG_UART5_PIN_GROUP_PB6_PB7)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_UART5_PIN_GROUP_PB22_PB23)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_22 | GPIO_PIN_23;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif
    }
#endif /* BSP_CONFIG_UART5_MODE_ASYNC */
#endif /* CHIP_GC9005 */
}

int bsp_uart_config(void)
{
#if(defined BSP_CONFIG_UART0_MODE_ASYNC)
    huart0.Instance = UART0;
    HAL_UART_StructInit(&huart0.Init);
    #ifdef BSP_CONFIG_UART0_BAUDRATES
    huart0.Init.BaudRate = BSP_CONFIG_UART0_BAUDRATES;
    #endif /* BSP_CONFIG_UART0_BAUDRATES */

    #if(defined BSP_CONFIG_UART0_WORDLENGTH_8)
    huart0.Init.WordLength = UART_WORDLENGTH_8B;
    #elif(defined BSP_CONFIG_UART0_WORDLENGTH_9)
    huart0.Init.WordLength = UART_WORDLENGTH_9B;
    #endif /* BSP_CONFIG_UART0_BAUDRATES */

    #if(defined UART_STOPBITS_1)
    huart0.Init.StopBits = UART_STOPBITS_1;
    #elif(defined UART_STOPBITS_0_5)
    huart0.Init.StopBits = UART_STOPBITS_0_5;
    #elif(defined UART_STOPBITS_2)
    huart0.Init.StopBits = UART_STOPBITS_2;
    #elif(defined UART_STOPBITS_1_5)
    huart0.Init.StopBits = UART_STOPBITS_1_5;
    #endif

    #if(defined BSP_CONFIG_UART0_PARITY_NONE)
    huart0.Init.Parity = UART_PARITY_NONE;
    #elif(defined BSP_CONFIG_UART0_PARITY_EVEN)
    huart0.Init.Parity = UART_PARITY_EVEN;
    #elif(defined BSP_CONFIG_UART0_PARITY_ODD)
    huart0.Init.Parity = UART_PARITY_ODD;
    #endif

    #if(defined BSP_CONFIG_UART0_RX_AND_TX)
    huart0.Init.Mode = UART_MODE_TX_RX;
    #elif(defined BSP_CONFIG_UART0_RX_ONLY)
    huart0.Init.Mode = UART_MODE_RX;
    #elif(defined BSP_CONFIG_UART0_TX_ONLY)
    huart0.Init.Mode = UART_MODE_TX;
    #endif

    huart0.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart0.Init.ClockSource = 0;

    HAL_UART_RegisterCallback(&huart0, HAL_UART_MSPINIT_CB_ID, BSP_HAL_UART_MspInitCallback);
    HAL_UART_Init(&huart0);
#endif /* BSP_CONFIG_UART0_MODE_ASYNC */

#if(defined BSP_CONFIG_UART1_MODE_ASYNC)
    huart1.Instance = UART1;
    HAL_UART_StructInit(&huart1.Init);
    #ifdef BSP_CONFIG_UART1_BAUDRATES
    huart1.Init.BaudRate = BSP_CONFIG_UART1_BAUDRATES;
    #endif /* BSP_CONFIG_UART1_BAUDRATES */

    #if(defined BSP_CONFIG_UART1_WORDLENGTH_8)
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    #elif(defined BSP_CONFIG_UART1_WORDLENGTH_9)
    huart1.Init.WordLength = UART_WORDLENGTH_9B;
    #endif /* BSP_CONFIG_UART1_BAUDRATES */

    #if(defined UART_STOPBITS_1)
    huart1.Init.StopBits = UART_STOPBITS_1;
    #elif(defined UART_STOPBITS_0_5)
    huart1.Init.StopBits = UART_STOPBITS_0_5;
    #elif(defined UART_STOPBITS_2)
    huart1.Init.StopBits = UART_STOPBITS_2;
    #elif(defined UART_STOPBITS_1_5)
    huart1.Init.StopBits = UART_STOPBITS_1_5;
    #endif

    #if(defined BSP_CONFIG_UART1_PARITY_NONE)
    huart1.Init.Parity = UART_PARITY_NONE;
    #elif(defined BSP_CONFIG_UART1_PARITY_EVEN)
    huart1.Init.Parity = UART_PARITY_EVEN;
    #elif(defined BSP_CONFIG_UART1_PARITY_ODD)
    huart1.Init.Parity = UART_PARITY_ODD;
    #endif

    #if(defined BSP_CONFIG_UART1_RX_AND_TX)
    huart1.Init.Mode = UART_MODE_TX_RX;
    #elif(defined BSP_CONFIG_UART1_RX_ONLY)
    huart1.Init.Mode = UART_MODE_RX;
    #elif(defined BSP_CONFIG_UART1_TX_ONLY)
    huart1.Init.Mode = UART_MODE_TX;
    #endif

    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.ClockSource = 0;

    HAL_UART_RegisterCallback(&huart1, HAL_UART_MSPINIT_CB_ID, BSP_HAL_UART_MspInitCallback);
    HAL_UART_Init(&huart1);
#endif /* BSP_CONFIG_UART1_MODE_ASYNC */


#if(defined BSP_CONFIG_UART2_MODE_ASYNC)
    huart2.Instance = UART2;
    HAL_UART_StructInit(&huart2.Init);
    #ifdef BSP_CONFIG_UART2_BAUDRATES
    huart2.Init.BaudRate = BSP_CONFIG_UART2_BAUDRATES;
    #endif /* BSP_CONFIG_UART2_BAUDRATES */

    #if(defined BSP_CONFIG_UART2_WORDLENGTH_8)
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    #elif(defined BSP_CONFIG_UART2_WORDLENGTH_9)
    huart2.Init.WordLength = UART_WORDLENGTH_9B;
    #endif /* BSP_CONFIG_UART2_BAUDRATES */

    #if(defined UART_STOPBITS_1)
    huart2.Init.StopBits = UART_STOPBITS_1;
    #elif(defined UART_STOPBITS_0_5)
    huart2.Init.StopBits = UART_STOPBITS_0_5;
    #elif(defined UART_STOPBITS_2)
    huart2.Init.StopBits = UART_STOPBITS_2;
    #elif(defined UART_STOPBITS_1_5)
    huart2.Init.StopBits = UART_STOPBITS_1_5;
    #endif

    #if(defined BSP_CONFIG_UART2_PARITY_NONE)
    huart2.Init.Parity = UART_PARITY_NONE;
    #elif(defined BSP_CONFIG_UART2_PARITY_EVEN)
    huart2.Init.Parity = UART_PARITY_EVEN;
    #elif(defined BSP_CONFIG_UART2_PARITY_ODD)
    huart2.Init.Parity = UART_PARITY_ODD;
    #endif

    #if(defined BSP_CONFIG_UART2_RX_AND_TX)
    huart2.Init.Mode = UART_MODE_TX_RX;
    #elif(defined BSP_CONFIG_UART2_RX_ONLY)
    huart2.Init.Mode = UART_MODE_RX;
    #elif(defined BSP_CONFIG_UART2_TX_ONLY)
    huart2.Init.Mode = UART_MODE_TX;
    #endif

    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.ClockSource = 0;

    HAL_UART_RegisterCallback(&huart2, HAL_UART_MSPINIT_CB_ID, BSP_HAL_UART_MspInitCallback);
    HAL_UART_Init(&huart2);
#endif /* BSP_CONFIG_UART2_MODE_ASYNC */


#if(defined BSP_CONFIG_UART3_MODE_ASYNC)
    huart3.Instance = UART3;
    HAL_UART_StructInit(&huart3.Init);
    #ifdef BSP_CONFIG_UART3_BAUDRATES
    huart3.Init.BaudRate = BSP_CONFIG_UART3_BAUDRATES;
    #endif /* BSP_CONFIG_UART3_BAUDRATES */

    #if(defined BSP_CONFIG_UART3_WORDLENGTH_8)
    huart3.Init.WordLength = UART_WORDLENGTH_8B;
    #elif(defined BSP_CONFIG_UART3_WORDLENGTH_9)
    huart3.Init.WordLength = UART_WORDLENGTH_9B;
    #endif /* BSP_CONFIG_UART3_BAUDRATES */

    #if(defined UART_STOPBITS_1)
    huart3.Init.StopBits = UART_STOPBITS_1;
    #elif(defined UART_STOPBITS_0_5)
    huart3.Init.StopBits = UART_STOPBITS_0_5;
    #elif(defined UART_STOPBITS_2)
    huart3.Init.StopBits = UART_STOPBITS_2;
    #elif(defined UART_STOPBITS_1_5)
    huart3.Init.StopBits = UART_STOPBITS_1_5;
    #endif

    #if(defined BSP_CONFIG_UART3_PARITY_NONE)
    huart3.Init.Parity = UART_PARITY_NONE;
    #elif(defined BSP_CONFIG_UART3_PARITY_EVEN)
    huart3.Init.Parity = UART_PARITY_EVEN;
    #elif(defined BSP_CONFIG_UART3_PARITY_ODD)
    huart3.Init.Parity = UART_PARITY_ODD;
    #endif

    #if(defined BSP_CONFIG_UART3_RX_AND_TX)
    huart3.Init.Mode = UART_MODE_TX_RX;
    #elif(defined BSP_CONFIG_UART3_RX_ONLY)
    huart3.Init.Mode = UART_MODE_RX;
    #elif(defined BSP_CONFIG_UART3_TX_ONLY)
    huart3.Init.Mode = UART_MODE_TX;
    #endif

    huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart3.Init.ClockSource = 0;

    HAL_UART_RegisterCallback(&huart3, HAL_UART_MSPINIT_CB_ID, BSP_HAL_UART_MspInitCallback);
    HAL_UART_Init(&huart3);
#endif /* BSP_CONFIG_UART3_MODE_ASYNC */


#if(defined BSP_CONFIG_UART4_MODE_ASYNC)
    huart4.Instance = UART4;
    HAL_UART_StructInit(&huart4.Init);
    #ifdef BSP_CONFIG_UART4_BAUDRATES
    huart4.Init.BaudRate = BSP_CONFIG_UART4_BAUDRATES;
    #endif /* BSP_CONFIG_UART4_BAUDRATES */

    #if(defined BSP_CONFIG_UART4_WORDLENGTH_8)
    huart4.Init.WordLength = UART_WORDLENGTH_8B;
    #elif(defined BSP_CONFIG_UART4_WORDLENGTH_9)
    huart4.Init.WordLength = UART_WORDLENGTH_9B;
    #endif /* BSP_CONFIG_UART4_BAUDRATES */

    #if(defined UART_STOPBITS_1)
    huart4.Init.StopBits = UART_STOPBITS_1;
    #elif(defined UART_STOPBITS_0_5)
    huart4.Init.StopBits = UART_STOPBITS_0_5;
    #elif(defined UART_STOPBITS_2)
    huart4.Init.StopBits = UART_STOPBITS_2;
    #elif(defined UART_STOPBITS_1_5)
    huart4.Init.StopBits = UART_STOPBITS_1_5;
    #endif

    #if(defined BSP_CONFIG_UART4_PARITY_NONE)
    huart4.Init.Parity = UART_PARITY_NONE;
    #elif(defined BSP_CONFIG_UART4_PARITY_EVEN)
    huart4.Init.Parity = UART_PARITY_EVEN;
    #elif(defined BSP_CONFIG_UART4_PARITY_ODD)
    huart4.Init.Parity = UART_PARITY_ODD;
    #endif

    #if(defined BSP_CONFIG_UART4_RX_AND_TX)
    huart4.Init.Mode = UART_MODE_TX_RX;
    #elif(defined BSP_CONFIG_UART4_RX_ONLY)
    huart4.Init.Mode = UART_MODE_RX;
    #elif(defined BSP_CONFIG_UART4_TX_ONLY)
    huart4.Init.Mode = UART_MODE_TX;
    #endif

    huart4.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart4.Init.ClockSource = 0;

    HAL_UART_RegisterCallback(&huart4, HAL_UART_MSPINIT_CB_ID, BSP_HAL_UART_MspInitCallback);
    HAL_UART_Init(&huart4);
#endif /* BSP_CONFIG_UART4_MODE_ASYNC */


#if(defined BSP_CONFIG_UART5_MODE_ASYNC)
    huart5.Instance = UART5;
    HAL_UART_StructInit(&huart5.Init);
    #ifdef BSP_CONFIG_UART5_BAUDRATES
    huart5.Init.BaudRate = BSP_CONFIG_UART5_BAUDRATES;
    #endif /* BSP_CONFIG_UART5_BAUDRATES */

    #if(defined BSP_CONFIG_UART5_WORDLENGTH_8)
    huart5.Init.WordLength = UART_WORDLENGTH_8B;
    #elif(defined BSP_CONFIG_UART5_WORDLENGTH_9)
    huart5.Init.WordLength = UART_WORDLENGTH_9B;
    #endif /* BSP_CONFIG_UART5_BAUDRATES */

    #if(defined UART_STOPBITS_1)
    huart5.Init.StopBits = UART_STOPBITS_1;
    #elif(defined UART_STOPBITS_0_5)
    huart5.Init.StopBits = UART_STOPBITS_0_5;
    #elif(defined UART_STOPBITS_2)
    huart5.Init.StopBits = UART_STOPBITS_2;
    #elif(defined UART_STOPBITS_1_5)
    huart5.Init.StopBits = UART_STOPBITS_1_5;
    #endif

    #if(defined BSP_CONFIG_UART5_PARITY_NONE)
    huart5.Init.Parity = UART_PARITY_NONE;
    #elif(defined BSP_CONFIG_UART5_PARITY_EVEN)
    huart5.Init.Parity = UART_PARITY_EVEN;
    #elif(defined BSP_CONFIG_UART5_PARITY_ODD)
    huart5.Init.Parity = UART_PARITY_ODD;
    #endif

    #if(defined BSP_CONFIG_UART5_RX_AND_TX)
    huart5.Init.Mode = UART_MODE_TX_RX;
    #elif(defined BSP_CONFIG_UART5_RX_ONLY)
    huart5.Init.Mode = UART_MODE_RX;
    #elif(defined BSP_CONFIG_UART5_TX_ONLY)
    huart5.Init.Mode = UART_MODE_TX;
    #endif

    huart5.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart5.Init.ClockSource = 0;

    HAL_UART_RegisterCallback(&huart5, HAL_UART_MSPINIT_CB_ID, BSP_HAL_UART_MspInitCallback);
    HAL_UART_Init(&huart5);
#endif /* BSP_CONFIG_UART5_MODE_ASYNC */
	return 0;
}

#endif /* BSP_CONFIG_UART */
