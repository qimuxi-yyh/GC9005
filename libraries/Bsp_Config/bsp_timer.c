/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-14     huyt       the first version
 */
#include <gc90xx_hal.h>

#ifdef BSP_CONFIG_TIM

#ifdef BSP_CONFIG_TIM0
static TIM_HandleTypeDef htim0;
TIM_HandleTypeDef *BSP_get_tim0_handle(void)
{
    return &htim0;
}
#endif /* BSP_CONFIG_TIM0 */

#ifdef BSP_CONFIG_TIM1
static TIM_HandleTypeDef htim1;
TIM_HandleTypeDef *BSP_get_tim1_handle(void)
{
    return &htim1;
}
#endif /* BSP_CONFIG_TIM1 */

#ifdef BSP_CONFIG_TIM2
static TIM_HandleTypeDef htim2;
TIM_HandleTypeDef *BSP_get_tim2_handle(void)
{
    return &htim2;
}
#endif /* BSP_CONFIG_TIM2 */

#ifdef BSP_CONFIG_TIM3
static TIM_HandleTypeDef htim3;
TIM_HandleTypeDef *BSP_get_tim3_handle(void)
{
    return &htim3;
}
#endif /* BSP_CONFIG_TIM3 */

#ifdef BSP_CONFIG_TIM4
static TIM_HandleTypeDef htim4;
TIM_HandleTypeDef *BSP_get_tim4_handle(void)
{
    return &htim4;
}
#endif /* BSP_CONFIG_TIM4 */

#ifdef BSP_CONFIG_TIM5
static TIM_HandleTypeDef htim5;
TIM_HandleTypeDef *BSP_get_tim5_handle(void)
{
    return &htim5;
}
#endif /* BSP_CONFIG_TIM5 */

#ifdef BSP_CONFIG_TIM6
static TIM_HandleTypeDef htim6;
TIM_HandleTypeDef *BSP_get_tim6_handle(void)
{
    return &htim6;
}
#endif /* BSP_CONFIG_TIM6 */

#ifdef BSP_CONFIG_TIM10
static TIM_HandleTypeDef htim10;
TIM_HandleTypeDef *BSP_get_tim10_handle(void)
{
    return &htim10;
}
#endif /* BSP_CONFIG_TIM10 */


void TEST_HAL_TIM_PWM_MspInitCallback(TIM_HandleTypeDef *htim)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
#if(defined BSP_CONFIG_CHIP_GC9002)
//***TIM0****************************************************************************************
#if(defined BSP_CONFIG_TIM0 && !(defined BSP_CONFIG_TIM0_CH1_DISABLE))
    if(htim == BSP_get_tim0_handle()) {
#if(defined BSP_CONFIG_TIM0_PIN_GROUP_CH1_PA0)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF7;
        GPIO_InitStruct.Pin = GPIO_PIN_0;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH1_PA8)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF6;
        GPIO_InitStruct.Pin = GPIO_PIN_8;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH1_PA16)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_16;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH1_PB4)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_4;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH1_PB12)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_12;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM0_PIN_GROUP_CH1_PA0 */

#if(defined BSP_CONFIG_TIM0_PIN_GROUP_CH2_PA1)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF7;
        GPIO_InitStruct.Pin = GPIO_PIN_1;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH2_PA9)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF6;
        GPIO_InitStruct.Pin = GPIO_PIN_9;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH2_PA17)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_17;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH2_PB5)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_5;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH2_PB13)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_13;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM0_PIN_GROUP_CH2_PA1 */

#if(defined BSP_CONFIG_TIM0_PIN_GROUP_CH3_PA2)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF7;
        GPIO_InitStruct.Pin = GPIO_PIN_2;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH3_PA10)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF6;
        GPIO_InitStruct.Pin = GPIO_PIN_10;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH3_PA18)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_18;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH3_PB6)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_6;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH3_PB14)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_14;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM0_PIN_GROUP_CH3_PA1 */

#if(defined BSP_CONFIG_TIM0_PIN_GROUP_CH4_PA3)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF7;
        GPIO_InitStruct.Pin = GPIO_PIN_3;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH3_PA11)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF6;
        GPIO_InitStruct.Pin = GPIO_PIN_11;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH3_PA19)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_19;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH3_PB7)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_7;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH3_PB15)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_15;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM0_PIN_GROUP_CH4_PA3 */
    }
#endif /* BSP_CONFIG_TIM0 */

#if(defined BSP_CONFIG_TIM1 && !(defined BSP_CONFIG_TIM1_CH1_DISABLE))
    if(htim == BSP_get_tim1_handle()) {
#if(defined BSP_CONFIG_TIM1_PIN_GROUP_CH1_PA4)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF7;
        GPIO_InitStruct.Pin = GPIO_PIN_4;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH1_PA12)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF6;
        GPIO_InitStruct.Pin = GPIO_PIN_12;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH1_PB0)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_0;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH1_PB8)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_8;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH1_PB16)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_16;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM1_PIN_GROUP_CH1_PA4 */

#if(defined BSP_CONFIG_TIM1_PIN_GROUP_CH2_PA5)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF7;
        GPIO_InitStruct.Pin = GPIO_PIN_5;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH2_PA13)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF6;
        GPIO_InitStruct.Pin = GPIO_PIN_13;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH2_PB1)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_1;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH2_PB9)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_9;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH2_PB17)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_17;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM1_PIN_GROUP_CH2_PA5 */

#if(defined BSP_CONFIG_TIM1_PIN_GROUP_CH3_PA6)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF7;
        GPIO_InitStruct.Pin = GPIO_PIN_6;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH3_PA14)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF6;
        GPIO_InitStruct.Pin = GPIO_PIN_14;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH3_PB2)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_2;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH3_PB10)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_10;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH3_PB18)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_18;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM1_PIN_GROUP_CH3_PA6 */

#if(defined BSP_CONFIG_TIM1_PIN_GROUP_CH4_PA7)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF7;
        GPIO_InitStruct.Pin = GPIO_PIN_7;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH4_PA15)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF6;
        GPIO_InitStruct.Pin = GPIO_PIN_15;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH4_PB3)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_3;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH4_PB11)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_11;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH4_PB19)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_19;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM1_PIN_GROUP_CH4_PA7 */
    }
#endif /* BSP_CONFIG_TIM1 */

#elif(defined BSP_CONFIG_CHIP_GC9005)
//***TIM0****************************************************************************************
#if(defined BSP_CONFIG_TIM0 && !(defined BSP_CONFIG_TIM0_CH1_DISABLE))
    if(htim == BSP_get_tim0_handle()) {
#if(defined BSP_CONFIG_TIM0_PIN_GROUP_CH1_PB0)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_0;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH1_PC0)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_0;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM0_PIN_GROUP_CH1_PB0 */

#if(defined BSP_CONFIG_TIM0_PIN_GROUP_CH2_PB2)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_2;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH2_PC2)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_2;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM0_PIN_GROUP_CH2_PB2 */

#if(defined BSP_CONFIG_TIM0_PIN_GROUP_CH3_PB4)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_4;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH3_PC4)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_4;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM0_PIN_GROUP_CH3_PB4 */

#if(defined BSP_CONFIG_TIM0_PIN_GROUP_CH4_PB6)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_6;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM0_PIN_GROUP_CH4_PC6)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_6;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM0_PIN_GROUP_CH4_PB6 */
    }
#endif /* BSP_CONFIG_TIM0 */
//***TIM1****************************************************************************************
#if(defined BSP_CONFIG_TIM1 && !(defined BSP_CONFIG_TIM1_CH1_DISABLE))
    if(htim == BSP_get_tim1_handle()) {
#if(defined BSP_CONFIG_TIM1_PIN_GROUP_CH1_PB7)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_7;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH1_PC7)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_7;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM1_PIN_GROUP_CH1_PB7 */

#if(defined BSP_CONFIG_TIM1_PIN_GROUP_CH2_PB8)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_8;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH2_PC8)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_8;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM1_PIN_GROUP_CH2_PB8 */

#if(defined BSP_CONFIG_TIM1_PIN_GROUP_CH3_PB9)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_9;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH3_PC9)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_9;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM1_PIN_GROUP_CH3_PB9 */

#if(defined BSP_CONFIG_TIM1_PIN_GROUP_CH4_PB10)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_10;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM1_PIN_GROUP_CH4_PC10)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_10;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM1_PIN_GROUP_CH4_PB10 */
    }
#endif /* BSP_CONFIG_TIM1 */
//***TIM2****************************************************************************************
#if(defined BSP_CONFIG_TIM2 && !(defined BSP_CONFIG_TIM2_CH1_DISABLE))
    if(htim == BSP_get_tim2_handle()) {
#if(defined BSP_CONFIG_TIM2_PIN_GROUP_CH1_PB11)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_11;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM2_PIN_GROUP_CH1_PC11)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_11;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM2_PIN_GROUP_CH1_PB11 */

#if(defined BSP_CONFIG_TIM2_PIN_GROUP_CH2_PB12)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_12;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM2_PIN_GROUP_CH2_PC12)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_12;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM2_PIN_GROUP_CH2_PB12 */

#if(defined BSP_CONFIG_TIM2_PIN_GROUP_CH3_PB13)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_13;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM2_PIN_GROUP_CH3_PC13)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_13;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM2_PIN_GROUP_CH3_PB13 */

#if(defined BSP_CONFIG_TIM2_PIN_GROUP_CH4_PB14)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_14;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM2_PIN_GROUP_CH4_PC14)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_14;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM2_PIN_GROUP_CH4_PB14 */
    }
#endif /* BSP_CONFIG_TIM2 */
//***TIM3****************************************************************************************
#if(defined BSP_CONFIG_TIM3 && !(defined BSP_CONFIG_TIM3_CH1_DISABLE))
    if(htim == BSP_get_tim3_handle()) {
#if(defined BSP_CONFIG_TIM3_PIN_GROUP_CH1_PB15)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_15;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM3_PIN_GROUP_CH1_PC15)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_15;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM3_PIN_GROUP_CH1_PB15 */

#if(defined BSP_CONFIG_TIM3_PIN_GROUP_CH2_PB16)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_16;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM3_PIN_GROUP_CH2_PC16)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_16;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM3_PIN_GROUP_CH2_PB16 */

#if(defined BSP_CONFIG_TIM3_PIN_GROUP_CH3_PB17)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_17;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM3_PIN_GROUP_CH3_PC17)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_17;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM3_PIN_GROUP_CH3_PB17 */

#if(defined BSP_CONFIG_TIM3_PIN_GROUP_CH4_PB18)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_18;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM3_PIN_GROUP_CH4_PC18)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_18;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM3_PIN_GROUP_CH4_PB18 */
    }
#endif /* BSP_CONFIG_TIM3 */
//***TIM4****************************************************************************************
#if(defined BSP_CONFIG_TIM4 && !(defined BSP_CONFIG_TIM4_CH1_DISABLE))
    if(htim == BSP_get_tim4_handle()) {
#if(defined BSP_CONFIG_TIM4_PIN_GROUP_CH1_PB19)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_19;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM4_PIN_GROUP_CH1_PC19)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_19;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM4_PIN_GROUP_CH1_PB19 */

#if(defined BSP_CONFIG_TIM4_PIN_GROUP_CH2_PB20)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_20;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM4_PIN_GROUP_CH2_PC20)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_20;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM4_PIN_GROUP_CH2_PB20 */

#if(defined BSP_CONFIG_TIM4_PIN_GROUP_CH3_PB21)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_21;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM4_PIN_GROUP_CH3_PC21)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_21;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM4_PIN_GROUP_CH3_PB21 */

#if(defined BSP_CONFIG_TIM4_PIN_GROUP_CH4_PB22)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_22;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM4_PIN_GROUP_CH4_PC22)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_22;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM4_PIN_GROUP_CH4_PB22 */
    }
#endif /* BSP_CONFIG_TIM4 */
//***TIM5****************************************************************************************
#if(defined BSP_CONFIG_TIM5 && !(defined BSP_CONFIG_TIM5_CH1_DISABLE))
    if(htim == BSP_get_tim5_handle()) {
#if(defined BSP_CONFIG_TIM5_PIN_GROUP_CH1_PB23)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_23;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM5_PIN_GROUP_CH1_PC23)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_23;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM5_PIN_GROUP_CH1_PB23 */

#if(defined BSP_CONFIG_TIM5_PIN_GROUP_CH2_PB24)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_24;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM5_PIN_GROUP_CH2_PC24)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_24;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM5_PIN_GROUP_CH2_PB24 */

#if(defined BSP_CONFIG_TIM5_PIN_GROUP_CH3_PB25)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_25;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM5_PIN_GROUP_CH3_PC25)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_25;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM5_PIN_GROUP_CH3_PB25 */

#if(defined BSP_CONFIG_TIM5_PIN_GROUP_CH4_PB26)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_26;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM5_PIN_GROUP_CH4_PC26)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_26;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM5_PIN_GROUP_CH4_PB26 */
    }
#endif /* BSP_CONFIG_TIM5 */
//***TIM6****************************************************************************************
#if(defined BSP_CONFIG_TIM6 && !(defined BSP_CONFIG_TIM6_CH1_DISABLE))
    if(htim == BSP_get_tim6_handle()) {
#if(defined BSP_CONFIG_TIM6_PIN_GROUP_CH1_PB27)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_27;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM6_PIN_GROUP_CH1_PC27)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_27;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM6_PIN_GROUP_CH1_PB27 */

#if(defined BSP_CONFIG_TIM6_PIN_GROUP_CH2_PB28)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_28;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM6_PIN_GROUP_CH2_PC28)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_28;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM6_PIN_GROUP_CH2_PB28 */

#if(defined BSP_CONFIG_TIM6_PIN_GROUP_CH3_PB29)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_29;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM6_PIN_GROUP_CH3_PC29)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_29;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM6_PIN_GROUP_CH3_PB29 */

#if(defined BSP_CONFIG_TIM6_PIN_GROUP_CH4_PB30)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_30;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM6_PIN_GROUP_CH4_PC30)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_30;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM6_PIN_GROUP_CH4_PB30 */
    }
#endif /* BSP_CONFIG_TIM6 */
//***TIM10****************************************************************************************
#if(defined BSP_CONFIG_TIM10 && !(defined BSP_CONFIG_TIM10_CH1_DISABLE))
    if(htim == BSP_get_tim10_handle()) {
#if(defined BSP_CONFIG_TIM10_PIN_GROUP_CH1_PC1)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_1;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM10_PIN_GROUP_CH1_PD20)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_20;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM10_PIN_GROUP_CH1_PD24)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF6;
        GPIO_InitStruct.Pin = GPIO_PIN_24;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM10_PIN_GROUP_CH1_PD28)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_28;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM10_PIN_GROUP_CH1_PC1 */

#if(defined BSP_CONFIG_TIM10_PIN_GROUP_CH2_PC3)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_3;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM10_PIN_GROUP_CH2_PD21)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_21;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM10_PIN_GROUP_CH2_PD25)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF6;
        GPIO_InitStruct.Pin = GPIO_PIN_25;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM10_PIN_GROUP_CH2_PD29)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_29;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM10_PIN_GROUP_CH2_PC3 */

#if(defined BSP_CONFIG_TIM10_PIN_GROUP_CH3_PC3)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_5;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM10_PIN_GROUP_CH3_PD22)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_22;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM10_PIN_GROUP_CH3_PD26)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF6;
        GPIO_InitStruct.Pin = GPIO_PIN_26;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM10_PIN_GROUP_CH3_PC3 */

#if(defined BSP_CONFIG_TIM10_PIN_GROUP_CH4_PB31)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_31;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM10_PIN_GROUP_CH4_PD23)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_23;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM10_PIN_GROUP_CH4_PD27)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF6;
        GPIO_InitStruct.Pin = GPIO_PIN_27;
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_TIM10_PIN_GROUP_CH1_PC31)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_31;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#endif /* BSP_CONFIG_TIM10_PIN_GROUP_CH4_PB31 */
    }
#endif /* BSP_CONFIG_TIM10 */
#endif /* BSP_CONFIG_CHIP_GC9002 */
}

int bsp_tim_config(void)
{
    TIM_ClockConfigTypeDef sClockSourceConfig = {0};
    TIM_SlaveConfigTypeDef sSlaveConfig = {0};
    TIM_MasterConfigTypeDef sMasterConfig = {0};
    TIM_OC_InitTypeDef sConfigOC = {0};
    TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

#if(defined BSP_CONFIG_TIM0)
    htim0.Instance = TIM0;
    htim0.Init.Prescaler = BSP_CONFIG_TIM0_PSC;

    #if(defined BSP_CONFIG_TIM0_COUNTER_MODE_UP)
    htim0.Init.CounterMode = TIM_COUNTERMODE_UP;
    #elif(defined BSP_CONFIG_TIM0_COUNTER_MODE_DOWN)
    htim0.Init.CounterMode = TIM_COUNTERMODE_DOWN;
    #elif(defined BSP_CONFIG_TIM0_COUNTER_MODE_CENTER_ALIGN1)
    htim0.Init.CounterMode = TIM_COUNTERMODE_CENTERALIGNED1;
    #elif(defined BSP_CONFIG_TIM0_COUNTER_MODE_CENTER_ALIGN2)
    htim0.Init.CounterMode = TIM_COUNTERMODE_CENTERALIGNED2;
    #elif(defined BSP_CONFIG_TIM0_COUNTER_MODE_CENTER_ALIGN3)
    htim0.Init.CounterMode = TIM_COUNTERMODE_CENTERALIGNED3;
    #endif /* BSP_CONFIG_TIM0_COUNTER_MODE_UP */

    htim0.Init.Period = BSP_CONFIG_TIM0_COUNTER_PERIOD;

    #if(defined BSP_CONFIG_TIM0_INTERNAL_CLK_DIV_NO)
    htim0.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    #elif(defined BSP_CONFIG_TIM0_INTERNAL_CLK_DIV_2)
    htim0.Init.ClockDivision = TIM_CLOCKDIVISION_DIV2;
    #elif(defined BSP_CONFIG_TIM0_INTERNAL_CLK_DIV_4)
    htim0.Init.ClockDivision = TIM_CLOCKDIVISION_DIV4;
    #endif /* BSP_CONFIG_TIM0_INTERNAL_CLK_DIV_NO */

    htim0.Init.RepetitionCounter = BSP_CONFIG_TIM0_COUNTER_REPETITION;

    #if(defined BSP_CONFIG_TIM0_AUTO_RELOAD_PRELOAD_DISABLE)
    htim0.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    #elif(defined BSP_CONFIG_TIM0_AUTO_RELOAD_PRELOAD_ENABLE)
    htim0.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    #endif /* BSP_CONFIG_TIM0_AUTO_RELOAD_PRELOAD_DISABLE */

#if(defined BSP_CONFIG_TIM0_CH1_DISABLE && defined BSP_CONFIG_TIM0_CH2_DISABLE && defined BSP_CONFIG_TIM0_CH3_DISABLE && defined BSP_CONFIG_TIM0_CH4_DISABLE)
    HAL_TIM_Base_Init(&htim0);
#endif

#if(defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH1 || defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH1N || defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH1_CH1N)
    HAL_TIM_RegisterCallback(&htim0, HAL_TIM_PWM_MSPINIT_CB_ID, TEST_HAL_TIM_PWM_MspInitCallback);
    HAL_TIM_PWM_Init(&htim0);

    #if(defined BSP_CONFIG_TIM0_SLAVE_MODE_DISABLE || defined BSP_CONFIG_TIM0_SLAVE_MODE_DISABLE_BK1)
    sSlaveConfig.SlaveMode = TIM_SLAVEMODE_DISABLE;
    #elif(defined BSP_CONFIG_TIM0_SLAVE_MODE_EXT_CLOCK)
    sSlaveConfig.SlaveMode = TIM_SLAVEMODE_EXTERNAL1;
    #elif(defined BSP_CONFIG_TIM0_SLAVE_MODE_RESET)
    sSlaveConfig.SlaveMode = TIM_SLAVEMODE_RESET;
    #elif(defined BSP_CONFIG_TIM0_SLAVE_MODE_GATED)
    sSlaveConfig.SlaveMode = TIM_SLAVEMODE_GATED;
    #elif(defined BSP_CONFIG_TIM0_SLAVE_MODE_TRIGGER)
    sSlaveConfig.SlaveMode = TIM_SLAVEMODE_TRIGGER;
    #endif /* BSP_CONFIG_TIM0_SLAVE_MODE_DISABLE || BSP_CONFIG_TIM0_SLAVE_MODE_DISABLE_BK1 */

    #if(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_DISABLE)
    sSlaveConfig.InputTrigger = TIM_TS_NONE;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_ITR0)
    sSlaveConfig.InputTrigger = TIM_TS_ITR0;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_ITR1)
    sSlaveConfig.InputTrigger = TIM_TS_ITR1;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_ITR2)
    sSlaveConfig.InputTrigger = TIM_TS_ITR2;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_ITR3)
    sSlaveConfig.InputTrigger = TIM_TS_ITR3;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_ETR1)
    sSlaveConfig.InputTrigger = TIM_TS_ETRF;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_TI1_ED)
    sSlaveConfig.InputTrigger = TIM_TS_TI1F_ED;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_TI1FP1)
    sSlaveConfig.InputTrigger = TIM_TS_TI1FP1;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_TI1FP2)
    sSlaveConfig.InputTrigger = TIM_TS_TI2FP2;
    #endif /* BSP_CONFIG_TIM0_TRIGGER_SOURCE_DISABLE */

    #if(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_ETR1_POLARITY_NON_INV)
    sSlaveConfig.TriggerPolarity = TIM_TRIGGERPOLARITY_INVERTED;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_ETR1_POLARITY_INV)
    sSlaveConfig.TriggerPolarity = TIM_TRIGGERPOLARITY_NONINVERTED;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_POLARITY_RISING_EDGE)
    sSlaveConfig.TriggerPolarity = TIM_TRIGGERPOLARITY_RISING;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_POLARITY_FALLING_EDGE)
    sSlaveConfig.TriggerPolarity = TIM_TRIGGERPOLARITY_FALLING;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_POLARITY_BOTH_EDGE)
    sSlaveConfig.TriggerPolarity = TIM_TRIGGERPOLARITY_BOTHEDGE;
    #endif /* BSP_CONFIG_TIM0_TRIGGER_SOURCE_ETR1_POLARITY_NON_INV */

    #if(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_ETR1_PRES_NOT_USED)
    sSlaveConfig.TriggerPrescaler = TIM_TRIGGERPRESCALER_DIV1;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_ETR1_PRES_EVENTS_2)
    sSlaveConfig.TriggerPrescaler = TIM_TRIGGERPRESCALER_DIV2;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_ETR1_PRES_EVENTS_4)
    sSlaveConfig.TriggerPrescaler = TIM_TRIGGERPRESCALER_DIV4;
    #elif(defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_ETR1_PRES_EVENTS_8)
    sSlaveConfig.TriggerPrescaler = TIM_TRIGGERPRESCALER_DIV8;
    #endif /* BSP_CONFIG_TIM0_TRIGGER_SOURCE_ETR1_PRES_NOT_USED */

    #ifdef BSP_CONFIG_TIM0_HALL_SENSOR_INPUT_FILTER
    sSlaveConfig.TriggerFilter = BSP_CONFIG_TIM0_HALL_SENSOR_INPUT_FILTER;
    #endif /* BSP_CONFIG_TIM0_HALL_SENSOR_INPUT_FILTER */

#if(!defined BSP_CONFIG_TIM0_TRIGGER_SOURCE_DISABLE)
    HAL_TIM_SlaveConfigSynchro(&htim0, &sSlaveConfig);
#endif /*!BSP_CONFIG_TIM0_TRIGGER_SOURCE_DISABLE*/

#if(defined BSP_CONFIG_TIM0_CLOCK_SOURCE_INTERNAL)
    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
#elif(defined BSP_CONFIG_TIM0_CLOCK_SOURCE_ETR2)
    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_ETRMODE2;
#endif /* BSP_CONFIG_TIM0_CLOCK_SOURCE_DISABLE */

#if(defined BSP_CONFIG_TIM0_CLOCK_SOURCE_INTERNAL || BSP_CONFIG_TIM0_CLOCK_SOURCE_ETR2)
    HAL_TIM_ConfigClockSource(&htim0, &sClockSourceConfig);
#endif /* BSP_CONFIG_TIM0_CLOCK_SOURCE_INTERNAL || BSP_CONFIG_TIM0_CLOCK_SOURCE_ETR2 */

#endif /* defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH1 || defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH1N || defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH1_CH1N */

    #if(defined BSP_CONFIG_TIM0_TRI_EVT_RESET)
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
    #elif(defined BSP_CONFIG_TIM0_TRI_EVT_ENABLE)
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_ENABLE;
    #elif(defined BSP_CONFIG_TIM0_TRI_EVT_UPDATE)
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
    #elif(defined BSP_CONFIG_TIM0_TRI_EVT_CMP_PULSE)
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_OC1;
    #elif(defined BSP_CONFIG_TIM0_TRI_EVT_OUTPUT_CMP_OC1REF)
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_OC1REF;
    #elif(defined BSP_CONFIG_TIM0_TRI_EVT_OUTPUT_CMP_OC2REF)
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_OC2REF;
    #elif(defined BSP_CONFIG_TIM0_TRI_EVT_OUTPUT_CMP_OC3REF)
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_OC3REF;
    #elif(defined BSP_CONFIG_TIM0_TRI_EVT_OUTPUT_CMP_OC4REF)
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_OC4REF;
    #endif /* BSP_CONFIG_TIM0_TRI_EVT_RESET */

    #if(defined BSP_CONFIG_TIM0_MSM_DISABLE)
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    #elif(defined BSP_CONFIG_TIM0_MSM_ENABLE)
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_ENABLE;
    #endif /* BSP_CONFIG_TIM0_MSM_DISABLE */

    HAL_TIMEx_MasterConfigSynchronization(&htim0, &sMasterConfig);


#if(defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH1 || defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH1N || defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH1_CH1N)
    #if(defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_MODE1)
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    #elif(defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_MODE2)
    sConfigOC.OCMode = TIM_OCMODE_PWM2;
    #endif /* BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_MODE1 */

    sConfigOC.Pulse = BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_PULSE;

    #if(defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_PRELOAD_ENABLE)
    #elif(defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_PRELOAD_DISABLE)
    #endif /* BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_PRELOAD_ENABLE */

    #if(defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_FAST_ENABLE)
    sConfigOC.OCFastMode = TIM_OCFAST_ENABLE;
    #elif(defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_FAST_DISABLE)
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    #endif /* BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_PRELOAD_ENABLE */

    #if(defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_POLARITY_LOW)
    sConfigOC.OCPolarity = TIM_OCPOLARITY_LOW;
    sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    #elif(defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_POLARITY_HIGH)
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    #endif /* BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_PRELOAD_ENABLE */

    #if(defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_IDLE_SET)
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_SET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_SET;
    #elif(defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_IDLE_RESET)
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    #endif /* BSP_CONFIG_TIM0_CH1_PWM_GEN_CH_PRELOAD_ENABLE */

    HAL_TIM_PWM_ConfigChannel(&htim0, &sConfigOC, TIM_CHANNEL_1);
#endif /* defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH1 || defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH1N || defined BSP_CONFIG_TIM0_CH1_PWM_GEN_CH1_CH1N */

#if(defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH2 || defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH2N || defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH2_CH2N)
    #if(defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_MODE1)
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    #elif(defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_MODE2)
    sConfigOC.OCMode = TIM_OCMODE_PWM2;
    #endif /* BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_MODE1 */

    sConfigOC.Pulse = BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_PULSE;

    #if(defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_PRELOAD_ENABLE)
    #elif(defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_PRELOAD_DISABLE)
    #endif /* BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_PRELOAD_ENABLE */

    #if(defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_FAST_ENABLE)
    sConfigOC.OCFastMode = TIM_OCFAST_ENABLE;
    #elif(defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_FAST_DISABLE)
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    #endif /* BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_PRELOAD_ENABLE */

    #if(defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_POLARITY_LOW)
    sConfigOC.OCPolarity = TIM_OCPOLARITY_LOW;
    sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    #elif(defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_POLARITY_HIGH)
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    #endif /* BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_PRELOAD_ENABLE */

    #if(defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_IDLE_SET)
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_SET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_SET;
    #elif(defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_IDLE_RESET)
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    #endif /* BSP_CONFIG_TIM0_CH2_PWM_GEN_CH_PRELOAD_ENABLE */

    HAL_TIM_PWM_ConfigChannel(&htim0, &sConfigOC, TIM_CHANNEL_2);
#endif /* defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH1 || defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH1N || defined BSP_CONFIG_TIM0_CH2_PWM_GEN_CH1_CH1N */

#if(defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH3 || defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH3N || defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH3_CH3N)
    #if(defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_MODE1)
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    #elif(defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_MODE2)
    sConfigOC.OCMode = TIM_OCMODE_PWM2;
    #endif /* BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_MODE1 */

    sConfigOC.Pulse = BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_PULSE;

    #if(defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_PRELOAD_ENABLE)
    #elif(defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_PRELOAD_DISABLE)
    #endif /* BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_PRELOAD_ENABLE */

    #if(defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_FAST_ENABLE)
    sConfigOC.OCFastMode = TIM_OCFAST_ENABLE;
    #elif(defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_FAST_DISABLE)
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    #endif /* BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_PRELOAD_ENABLE */

    #if(defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_POLARITY_LOW)
    sConfigOC.OCPolarity = TIM_OCPOLARITY_LOW;
    sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    #elif(defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_POLARITY_HIGH)
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    #endif /* BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_PRELOAD_ENABLE */

    #if(defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_IDLE_SET)
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_SET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_SET;
    #elif(defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_IDLE_RESET)
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    #endif /* BSP_CONFIG_TIM0_CH3_PWM_GEN_CH_PRELOAD_ENABLE */

    HAL_TIM_PWM_ConfigChannel(&htim0, &sConfigOC, TIM_CHANNEL_3);
#endif /* defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH1 || defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH1N || defined BSP_CONFIG_TIM0_CH3_PWM_GEN_CH1_CH1N */

#if(defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH4 || defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH4N || defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH4_CH4N)
    #if(defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_MODE1)
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    #elif(defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_MODE2)
    sConfigOC.OCMode = TIM_OCMODE_PWM2;
    #endif /* BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_MODE1 */

    sConfigOC.Pulse = BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_PULSE;

    #if(defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_PRELOAD_ENABLE)
    #elif(defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_PRELOAD_DISABLE)
    #endif /* BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_PRELOAD_ENABLE */

    #if(defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_FAST_ENABLE)
    sConfigOC.OCFastMode = TIM_OCFAST_ENABLE;
    #elif(defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_FAST_DISABLE)
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    #endif /* BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_PRELOAD_ENABLE */

    #if(defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_POLARITY_LOW)
    sConfigOC.OCPolarity = TIM_OCPOLARITY_LOW;
    sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    #elif(defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_POLARITY_HIGH)
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    #endif /* BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_PRELOAD_ENABLE */

    #if(defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_IDLE_SET)
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_SET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_SET;
    #elif(defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_IDLE_RESET)
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    #endif /* BSP_CONFIG_TIM0_CH4_PWM_GEN_CH_PRELOAD_ENABLE */

    HAL_TIM_PWM_ConfigChannel(&htim0, &sConfigOC, TIM_CHANNEL_4);
#endif /* defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH1 || defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH1N || defined BSP_CONFIG_TIM0_CH4_PWM_GEN_CH1_CH1N */

#endif /* BSP_CONFIG_TIM0 */
    return 0;
}

#endif /* BSP_CONFIG_TIM */
