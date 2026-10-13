/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-06-11     huyt       the first version
 */
#include <gc90xx_hal.h>

#ifdef BSP_CONFIG_GPIO_PIN

int bsp_pin_config(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    HAL_GPIO_StructInit(&GPIO_InitStruct);

#if(defined BSP_CONFIG_PIN_PA0)
    GPIO_InitStruct.Pin = GPIO_PIN_0;
    #if(defined BSP_CONFIG_PIN_PA0_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA0_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA0_PULL */

#if(defined BSP_CONFIG_PIN_PA0_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA0_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA0_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA0_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA0_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA0_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA0_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA0_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA0_MODE */
#endif /* BSP_CONFIG_PIN_PA0 */


#if(defined BSP_CONFIG_PIN_PA1)
    GPIO_InitStruct.Pin = GPIO_PIN_1;
    #if(defined BSP_CONFIG_PIN_PA1_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA1_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA1_PULL */

#if(defined BSP_CONFIG_PIN_PA1_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA1_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA1_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA1_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA1_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA1_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA1_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA1_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA1_MODE */
#endif /* BSP_CONFIG_PIN_PA1 */


#if(defined BSP_CONFIG_PIN_PA2)
    GPIO_InitStruct.Pin = GPIO_PIN_2;
    #if(defined BSP_CONFIG_PIN_PA2_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA2_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA2_PULL */

#if(defined BSP_CONFIG_PIN_PA2_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA2_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA2_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA2_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA2_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA2_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA2_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA2_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA2_MODE */
#endif /* BSP_CONFIG_PIN_PA2 */


#if(defined BSP_CONFIG_PIN_PA3)
    GPIO_InitStruct.Pin = GPIO_PIN_3;
    #if(defined BSP_CONFIG_PIN_PA3_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA3_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA3_PULL */

#if(defined BSP_CONFIG_PIN_PA3_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA3_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA3_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA3_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA3_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA3_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA3_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA3_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA3_MODE */
#endif /* BSP_CONFIG_PIN_PA3 */


#if(defined BSP_CONFIG_PIN_PA4)
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    #if(defined BSP_CONFIG_PIN_PA4_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA4_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA4_PULL */

#if(defined BSP_CONFIG_PIN_PA4_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA4_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA4_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA4_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA4_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA4_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA4_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA4_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA4_MODE */
#endif /* BSP_CONFIG_PIN_PA4 */


#if(defined BSP_CONFIG_PIN_PA5)
    GPIO_InitStruct.Pin = GPIO_PIN_5;
    #if(defined BSP_CONFIG_PIN_PA5_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA5_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA5_PULL */

#if(defined BSP_CONFIG_PIN_PA5_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA5_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA5_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA5_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA5_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA5_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA5_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA5_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA5_MODE */
#endif /* BSP_CONFIG_PIN_PA5 */


#if(defined BSP_CONFIG_PIN_PA6)
    GPIO_InitStruct.Pin = GPIO_PIN_6;
    #if(defined BSP_CONFIG_PIN_PA6_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA6_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA6_PULL */

#if(defined BSP_CONFIG_PIN_PA6_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA6_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA6_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA6_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA6_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA6_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA6_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA6_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA6_MODE */
#endif /* BSP_CONFIG_PIN_PA6 */


#if(defined BSP_CONFIG_PIN_PA6)
    GPIO_InitStruct.Pin = GPIO_PIN_7;
    #if(defined BSP_CONFIG_PIN_PA6_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA6_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA6_PULL */

#if(defined BSP_CONFIG_PIN_PA6_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA6_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA6_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA6_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA6_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA6_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA6_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA6_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA6_MODE */
#endif /* BSP_CONFIG_PIN_PA6 */


#if(defined BSP_CONFIG_PIN_PA7)
    GPIO_InitStruct.Pin = GPIO_PIN_7;
    #if(defined BSP_CONFIG_PIN_PA7_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA7_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA7_PULL */

#if(defined BSP_CONFIG_PIN_PA7_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA7_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA7_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA7_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA7_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA7_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA7_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA7_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA7_MODE */
#endif /* BSP_CONFIG_PIN_PA7 */


#if(defined BSP_CONFIG_PIN_PA8)
    GPIO_InitStruct.Pin = GPIO_PIN_8;
    #if(defined BSP_CONFIG_PIN_PA8_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA8_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA8_PULL */

#if(defined BSP_CONFIG_PIN_PA8_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA8_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA8_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA8_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA8_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA8_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA8_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA8_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA8_MODE */
#endif /* BSP_CONFIG_PIN_PA8 */


#if(defined BSP_CONFIG_PIN_PA9)
    GPIO_InitStruct.Pin = GPIO_PIN_9;
    #if(defined BSP_CONFIG_PIN_PA9_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA9_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA9_PULL */

#if(defined BSP_CONFIG_PIN_PA9_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA9_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA9_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA9_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA9_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA9_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA9_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA9_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA9_MODE */
#endif /* BSP_CONFIG_PIN_PA9 */


#if(defined BSP_CONFIG_PIN_PA10)
    GPIO_InitStruct.Pin = GPIO_PIN_10;
    #if(defined BSP_CONFIG_PIN_PA10_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA10_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA10_PULL */

#if(defined BSP_CONFIG_PIN_PA10_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA10_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA10_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA10_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA10_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA10_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA10_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA10_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA10_MODE */
#endif /* BSP_CONFIG_PIN_PA10 */


#if(defined BSP_CONFIG_PIN_PA11)
    GPIO_InitStruct.Pin = GPIO_PIN_11;
    #if(defined BSP_CONFIG_PIN_PA11_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA11_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA11_PULL */

#if(defined BSP_CONFIG_PIN_PA11_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA11_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA11_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA11_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA11_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA11_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA11_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA11_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA11_MODE */
#endif /* BSP_CONFIG_PIN_PA11 */


#if(defined BSP_CONFIG_PIN_PA12)
    GPIO_InitStruct.Pin = GPIO_PIN_12;
    #if(defined BSP_CONFIG_PIN_PA12_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA12_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA12_PULL */

#if(defined BSP_CONFIG_PIN_PA12_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA12_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA12_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA12_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA12_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA12_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA12_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA12_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA12_MODE */
#endif /* BSP_CONFIG_PIN_PA12 */


#if(defined BSP_CONFIG_PIN_PA13)
    GPIO_InitStruct.Pin = GPIO_PIN_13;
    #if(defined BSP_CONFIG_PIN_PA13_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA13_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA13_PULL */

#if(defined BSP_CONFIG_PIN_PA13_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA13_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA13_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA13_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA13_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA13_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA13_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA13_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA13_MODE */
#endif /* BSP_CONFIG_PIN_PA13 */


#if(defined BSP_CONFIG_PIN_PA14)
    GPIO_InitStruct.Pin = GPIO_PIN_14;
    #if(defined BSP_CONFIG_PIN_PA14_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA14_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA14_PULL */

#if(defined BSP_CONFIG_PIN_PA14_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA14_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA14_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA14_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA14_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA14_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA14_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA14_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA14_MODE */
#endif /* BSP_CONFIG_PIN_PA14 */


#if(defined BSP_CONFIG_PIN_PA15)
    GPIO_InitStruct.Pin = GPIO_PIN_15;
    #if(defined BSP_CONFIG_PIN_PA15_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA15_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA15_PULL */

#if(defined BSP_CONFIG_PIN_PA15_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA15_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA15_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA15_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA15_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA15_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA15_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA15_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA15_MODE */
#endif /* BSP_CONFIG_PIN_PA15 */


#if(defined BSP_CONFIG_PIN_PA16)
    GPIO_InitStruct.Pin = GPIO_PIN_16;
    #if(defined BSP_CONFIG_PIN_PA16_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA16_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA16_PULL */

#if(defined BSP_CONFIG_PIN_PA16_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA16_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA16_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA16_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA16_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA16_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA16_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA16_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA16_MODE */
#endif /* BSP_CONFIG_PIN_PA16 */


#if(defined BSP_CONFIG_PIN_PA17)
    GPIO_InitStruct.Pin = GPIO_PIN_17;
    #if(defined BSP_CONFIG_PIN_PA17_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA17_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA17_PULL */

#if(defined BSP_CONFIG_PIN_PA17_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA17_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA17_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA17_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA17_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA17_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA17_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA17_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA17_MODE */
#endif /* BSP_CONFIG_PIN_PA17 */


#if(defined BSP_CONFIG_PIN_PA18)
    GPIO_InitStruct.Pin = GPIO_PIN_18;
    #if(defined BSP_CONFIG_PIN_PA18_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA18_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA18_PULL */

#if(defined BSP_CONFIG_PIN_PA18_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA18_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA18_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA18_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA18_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA18_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA18_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA18_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA18_MODE */
#endif /* BSP_CONFIG_PIN_PA18 */


#if(defined BSP_CONFIG_PIN_PA19)
    GPIO_InitStruct.Pin = GPIO_PIN_19;
    #if(defined BSP_CONFIG_PIN_PA19_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA19_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA19_PULL */

#if(defined BSP_CONFIG_PIN_PA19_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA19_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA19_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA19_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA19_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA19_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA19_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA19_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA19_MODE */
#endif /* BSP_CONFIG_PIN_PA19 */


#if(defined BSP_CONFIG_PIN_PA20)
    GPIO_InitStruct.Pin = GPIO_PIN_20;
    #if(defined BSP_CONFIG_PIN_PA20_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA20_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA20_PULL */

#if(defined BSP_CONFIG_PIN_PA20_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA20_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA20_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA20_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA20_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA20_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA20_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA20_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA20_MODE */
#endif /* BSP_CONFIG_PIN_PA20 */


#if(defined BSP_CONFIG_PIN_PA21)
    GPIO_InitStruct.Pin = GPIO_PIN_21;
    #if(defined BSP_CONFIG_PIN_PA21_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA21_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA21_PULL */

#if(defined BSP_CONFIG_PIN_PA21_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA21_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA21_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA21_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA21_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA21_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA21_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA21_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA21_MODE */
#endif /* BSP_CONFIG_PIN_PA21 */


#if(defined BSP_CONFIG_PIN_PA22)
    GPIO_InitStruct.Pin = GPIO_PIN_22;
    #if(defined BSP_CONFIG_PIN_PA22_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA22_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA22_PULL */

#if(defined BSP_CONFIG_PIN_PA22_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA22_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA22_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA22_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA22_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA22_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA22_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA22_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA22_MODE */
#endif /* BSP_CONFIG_PIN_PA22 */


#if(defined BSP_CONFIG_PIN_PA23)
    GPIO_InitStruct.Pin = GPIO_PIN_23;
    #if(defined BSP_CONFIG_PIN_PA23_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA23_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA23_PULL */

#if(defined BSP_CONFIG_PIN_PA23_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA23_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA23_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA23_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA23_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA23_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA23_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA23_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA23_MODE */
#endif /* BSP_CONFIG_PIN_PA23 */


#if(defined BSP_CONFIG_PIN_PA24)
    GPIO_InitStruct.Pin = GPIO_PIN_24;
    #if(defined BSP_CONFIG_PIN_PA24_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA24_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA24_PULL */

#if(defined BSP_CONFIG_PIN_PA24_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA24_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA24_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA24_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA24_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA24_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA24_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA24_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA24_MODE */
#endif /* BSP_CONFIG_PIN_PA24 */


#if(defined BSP_CONFIG_PIN_PA25)
    GPIO_InitStruct.Pin = GPIO_PIN_25;
    #if(defined BSP_CONFIG_PIN_PA25_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA25_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA25_PULL */

#if(defined BSP_CONFIG_PIN_PA25_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA25_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA25_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA25_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA25_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA25_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA25_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA25_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA25_MODE */
#endif /* BSP_CONFIG_PIN_PA25 */


#if(defined BSP_CONFIG_PIN_PA26)
    GPIO_InitStruct.Pin = GPIO_PIN_26;
    #if(defined BSP_CONFIG_PIN_PA26_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA26_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA26_PULL */

#if(defined BSP_CONFIG_PIN_PA26_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA26_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA26_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA26_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA26_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA26_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA26_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA26_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA26_MODE */
#endif /* BSP_CONFIG_PIN_PA26 */


#if(defined BSP_CONFIG_PIN_PA27)
    GPIO_InitStruct.Pin = GPIO_PIN_27;
    #if(defined BSP_CONFIG_PIN_PA27_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA27_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA27_PULL */

#if(defined BSP_CONFIG_PIN_PA27_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA27_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA27_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA27_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA27_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA27_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA27_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA27_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA27_MODE */
#endif /* BSP_CONFIG_PIN_PA27 */


#if(defined BSP_CONFIG_PIN_PA28)
    GPIO_InitStruct.Pin = GPIO_PIN_28;
    #if(defined BSP_CONFIG_PIN_PA28_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA28_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA28_PULL */

#if(defined BSP_CONFIG_PIN_PA28_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA28_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA28_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA28_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA28_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA28_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA28_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA28_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA28_MODE */
#endif /* BSP_CONFIG_PIN_PA28 */


#if(defined BSP_CONFIG_PIN_PA29)
    GPIO_InitStruct.Pin = GPIO_PIN_29;
    #if(defined BSP_CONFIG_PIN_PA29_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA29_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA29_PULL */

#if(defined BSP_CONFIG_PIN_PA29_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA29_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA29_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA29_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA29_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA29_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA29_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA29_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA29_MODE */
#endif /* BSP_CONFIG_PIN_PA29 */


#if(defined BSP_CONFIG_PIN_PA30)
    GPIO_InitStruct.Pin = GPIO_PIN_30;
    #if(defined BSP_CONFIG_PIN_PA30_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA30_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA30_PULL */

#if(defined BSP_CONFIG_PIN_PA30_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA30_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA30_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA30_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA30_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA30_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA30_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA30_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA30_MODE */
#endif /* BSP_CONFIG_PIN_PA30 */


#if(defined BSP_CONFIG_PIN_PA31)
    GPIO_InitStruct.Pin = GPIO_PIN_31;
    #if(defined BSP_CONFIG_PIN_PA31_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PA31_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PA31_PULL */

#if(defined BSP_CONFIG_PIN_PA31_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PA31_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PA31_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PA31_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PA31_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PA31_SPED */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PA31_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PA31_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PA31_MODE */
#endif /* BSP_CONFIG_PIN_PA31 */




#if(defined BSP_CONFIG_PIN_PB0)
    GPIO_InitStruct.Pin = GPIO_PIN_0;
    #if(defined BSP_CONFIG_PIN_PB0_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB0_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB0_PULL */

#if(defined BSP_CONFIG_PIN_PB0_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB0_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB0_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB0_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB0_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB0_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB0_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB0_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB0_MODE */
#endif /* BSP_CONFIG_PIN_PB0 */


#if(defined BSP_CONFIG_PIN_PB1)
    GPIO_InitStruct.Pin = GPIO_PIN_1;
    #if(defined BSP_CONFIG_PIN_PB1_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB1_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB1_PULL */

#if(defined BSP_CONFIG_PIN_PB1_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB1_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB1_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB1_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB1_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB1_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB1_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB1_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB1_MODE */
#endif /* BSP_CONFIG_PIN_PB1 */


#if(defined BSP_CONFIG_PIN_PB2)
    GPIO_InitStruct.Pin = GPIO_PIN_2;
    #if(defined BSP_CONFIG_PIN_PB2_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB2_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB2_PULL */

#if(defined BSP_CONFIG_PIN_PB2_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB2_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB2_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB2_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB2_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB2_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB2_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB2_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB2_MODE */
#endif /* BSP_CONFIG_PIN_PB2 */


#if(defined BSP_CONFIG_PIN_PB3)
    GPIO_InitStruct.Pin = GPIO_PIN_3;
    #if(defined BSP_CONFIG_PIN_PB3_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB3_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB3_PULL */

#if(defined BSP_CONFIG_PIN_PB3_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB3_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB3_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB3_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB3_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB3_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB3_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB3_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB3_MODE */
#endif /* BSP_CONFIG_PIN_PB3 */


#if(defined BSP_CONFIG_PIN_PB4)
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    #if(defined BSP_CONFIG_PIN_PB4_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB4_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB4_PULL */

#if(defined BSP_CONFIG_PIN_PB4_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB4_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB4_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB4_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB4_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB4_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB4_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB4_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB4_MODE */
#endif /* BSP_CONFIG_PIN_PB4 */


#if(defined BSP_CONFIG_PIN_PB5)
    GPIO_InitStruct.Pin = GPIO_PIN_5;
    #if(defined BSP_CONFIG_PIN_PB5_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB5_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB5_PULL */

#if(defined BSP_CONFIG_PIN_PB5_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB5_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB5_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB5_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB5_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB5_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB5_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB5_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB5_MODE */
#endif /* BSP_CONFIG_PIN_PB5 */


#if(defined BSP_CONFIG_PIN_PB6)
    GPIO_InitStruct.Pin = GPIO_PIN_6;
    #if(defined BSP_CONFIG_PIN_PB6_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB6_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB6_PULL */

#if(defined BSP_CONFIG_PIN_PB6_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB6_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB6_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB6_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB6_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB6_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB6_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB6_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB6_MODE */
#endif /* BSP_CONFIG_PIN_PB6 */


#if(defined BSP_CONFIG_PIN_PB6)
    GPIO_InitStruct.Pin = GPIO_PIN_7;
    #if(defined BSP_CONFIG_PIN_PB6_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB6_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB6_PULL */

#if(defined BSP_CONFIG_PIN_PB6_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB6_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB6_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB6_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB6_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB6_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB6_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB6_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB6_MODE */
#endif /* BSP_CONFIG_PIN_PB6 */


#if(defined BSP_CONFIG_PIN_PB7)
    GPIO_InitStruct.Pin = GPIO_PIN_7;
    #if(defined BSP_CONFIG_PIN_PB7_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB7_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB7_PULL */

#if(defined BSP_CONFIG_PIN_PB7_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB7_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB7_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB7_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB7_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB7_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB7_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB7_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB7_MODE */
#endif /* BSP_CONFIG_PIN_PB7 */


#if(defined BSP_CONFIG_PIN_PB8)
    GPIO_InitStruct.Pin = GPIO_PIN_8;
    #if(defined BSP_CONFIG_PIN_PB8_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB8_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB8_PULL */

#if(defined BSP_CONFIG_PIN_PB8_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB8_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB8_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB8_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB8_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB8_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB8_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB8_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB8_MODE */
#endif /* BSP_CONFIG_PIN_PB8 */


#if(defined BSP_CONFIG_PIN_PB9)
    GPIO_InitStruct.Pin = GPIO_PIN_9;
    #if(defined BSP_CONFIG_PIN_PB9_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB9_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB9_PULL */

#if(defined BSP_CONFIG_PIN_PB9_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB9_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB9_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB9_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB9_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB9_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB9_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB9_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB9_MODE */
#endif /* BSP_CONFIG_PIN_PB9 */


#if(defined BSP_CONFIG_PIN_PB10)
    GPIO_InitStruct.Pin = GPIO_PIN_10;
    #if(defined BSP_CONFIG_PIN_PB10_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB10_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB10_PULL */

#if(defined BSP_CONFIG_PIN_PB10_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB10_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB10_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB10_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB10_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB10_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB10_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB10_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB10_MODE */
#endif /* BSP_CONFIG_PIN_PB10 */


#if(defined BSP_CONFIG_PIN_PB11)
    GPIO_InitStruct.Pin = GPIO_PIN_11;
    #if(defined BSP_CONFIG_PIN_PB11_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB11_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB11_PULL */

#if(defined BSP_CONFIG_PIN_PB11_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB11_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB11_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB11_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB11_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB11_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB11_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB11_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB11_MODE */
#endif /* BSP_CONFIG_PIN_PB11 */


#if(defined BSP_CONFIG_PIN_PB12)
    GPIO_InitStruct.Pin = GPIO_PIN_12;
    #if(defined BSP_CONFIG_PIN_PB12_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB12_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB12_PULL */

#if(defined BSP_CONFIG_PIN_PB12_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB12_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB12_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB12_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB12_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB12_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB12_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB12_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB12_MODE */
#endif /* BSP_CONFIG_PIN_PB12 */


#if(defined BSP_CONFIG_PIN_PB13)
    GPIO_InitStruct.Pin = GPIO_PIN_13;
    #if(defined BSP_CONFIG_PIN_PB13_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB13_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB13_PULL */

#if(defined BSP_CONFIG_PIN_PB13_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB13_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB13_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB13_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB13_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB13_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB13_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB13_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB13_MODE */
#endif /* BSP_CONFIG_PIN_PB13 */


#if(defined BSP_CONFIG_PIN_PB14)
    GPIO_InitStruct.Pin = GPIO_PIN_14;
    #if(defined BSP_CONFIG_PIN_PB14_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB14_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB14_PULL */

#if(defined BSP_CONFIG_PIN_PB14_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB14_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB14_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB14_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB14_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB14_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB14_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB14_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB14_MODE */
#endif /* BSP_CONFIG_PIN_PB14 */


#if(defined BSP_CONFIG_PIN_PB15)
    GPIO_InitStruct.Pin = GPIO_PIN_15;
    #if(defined BSP_CONFIG_PIN_PB15_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB15_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB15_PULL */

#if(defined BSP_CONFIG_PIN_PB15_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB15_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB15_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB15_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB15_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB15_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB15_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB15_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB15_MODE */
#endif /* BSP_CONFIG_PIN_PB15 */


#if(defined BSP_CONFIG_PIN_PB16)
    GPIO_InitStruct.Pin = GPIO_PIN_16;
    #if(defined BSP_CONFIG_PIN_PB16_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB16_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB16_PULL */

#if(defined BSP_CONFIG_PIN_PB16_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB16_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB16_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB16_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB16_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB16_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB16_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB16_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB16_MODE */
#endif /* BSP_CONFIG_PIN_PB16 */


#if(defined BSP_CONFIG_PIN_PB17)
    GPIO_InitStruct.Pin = GPIO_PIN_17;
    #if(defined BSP_CONFIG_PIN_PB17_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB17_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB17_PULL */

#if(defined BSP_CONFIG_PIN_PB17_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB17_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB17_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB17_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB17_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB17_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB17_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB17_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB17_MODE */
#endif /* BSP_CONFIG_PIN_PB17 */


#if(defined BSP_CONFIG_PIN_PB18)
    GPIO_InitStruct.Pin = GPIO_PIN_18;
    #if(defined BSP_CONFIG_PIN_PB18_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB18_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB18_PULL */

#if(defined BSP_CONFIG_PIN_PB18_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB18_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB18_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB18_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB18_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB18_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB18_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB18_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB18_MODE */
#endif /* BSP_CONFIG_PIN_PB18 */


#if(defined BSP_CONFIG_PIN_PB19)
    GPIO_InitStruct.Pin = GPIO_PIN_19;
    #if(defined BSP_CONFIG_PIN_PB19_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB19_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB19_PULL */

#if(defined BSP_CONFIG_PIN_PB19_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB19_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB19_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB19_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB19_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB19_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB19_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB19_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB19_MODE */
#endif /* BSP_CONFIG_PIN_PB19 */


#if(defined BSP_CONFIG_PIN_PB20)
    GPIO_InitStruct.Pin = GPIO_PIN_20;
    #if(defined BSP_CONFIG_PIN_PB20_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB20_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB20_PULL */

#if(defined BSP_CONFIG_PIN_PB20_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB20_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB20_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB20_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB20_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB20_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB20_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB20_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB20_MODE */
#endif /* BSP_CONFIG_PIN_PB20 */


#if(defined BSP_CONFIG_PIN_PB21)
    GPIO_InitStruct.Pin = GPIO_PIN_21;
    #if(defined BSP_CONFIG_PIN_PB21_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB21_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB21_PULL */

#if(defined BSP_CONFIG_PIN_PB21_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB21_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB21_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB21_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB21_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB21_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB21_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB21_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB21_MODE */
#endif /* BSP_CONFIG_PIN_PB21 */


#if(defined BSP_CONFIG_PIN_PB22)
    GPIO_InitStruct.Pin = GPIO_PIN_22;
    #if(defined BSP_CONFIG_PIN_PB22_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB22_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB22_PULL */

#if(defined BSP_CONFIG_PIN_PB22_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB22_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB22_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB22_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB22_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB22_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB22_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB22_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB22_MODE */
#endif /* BSP_CONFIG_PIN_PB22 */


#if(defined BSP_CONFIG_PIN_PB23)
    GPIO_InitStruct.Pin = GPIO_PIN_23;
    #if(defined BSP_CONFIG_PIN_PB23_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB23_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB23_PULL */

#if(defined BSP_CONFIG_PIN_PB23_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB23_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB23_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB23_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB23_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB23_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB23_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB23_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB23_MODE */
#endif /* BSP_CONFIG_PIN_PB23 */


#if(defined BSP_CONFIG_PIN_PB24)
    GPIO_InitStruct.Pin = GPIO_PIN_24;
    #if(defined BSP_CONFIG_PIN_PB24_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB24_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB24_PULL */

#if(defined BSP_CONFIG_PIN_PB24_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB24_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB24_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB24_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB24_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB24_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB24_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB24_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB24_MODE */
#endif /* BSP_CONFIG_PIN_PB24 */


#if(defined BSP_CONFIG_PIN_PB25)
    GPIO_InitStruct.Pin = GPIO_PIN_25;
    #if(defined BSP_CONFIG_PIN_PB25_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB25_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB25_PULL */

#if(defined BSP_CONFIG_PIN_PB25_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB25_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB25_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB25_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB25_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB25_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB25_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB25_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB25_MODE */
#endif /* BSP_CONFIG_PIN_PB25 */


#if(defined BSP_CONFIG_PIN_PB26)
    GPIO_InitStruct.Pin = GPIO_PIN_26;
    #if(defined BSP_CONFIG_PIN_PB26_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB26_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB26_PULL */

#if(defined BSP_CONFIG_PIN_PB26_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB26_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB26_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB26_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB26_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB26_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB26_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB26_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB26_MODE */
#endif /* BSP_CONFIG_PIN_PB26 */


#if(defined BSP_CONFIG_PIN_PB27)
    GPIO_InitStruct.Pin = GPIO_PIN_27;
    #if(defined BSP_CONFIG_PIN_PB27_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB27_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB27_PULL */

#if(defined BSP_CONFIG_PIN_PB27_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB27_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB27_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB27_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB27_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB27_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB27_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB27_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB27_MODE */
#endif /* BSP_CONFIG_PIN_PB27 */


#if(defined BSP_CONFIG_PIN_PB28)
    GPIO_InitStruct.Pin = GPIO_PIN_28;
    #if(defined BSP_CONFIG_PIN_PB28_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB28_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB28_PULL */

#if(defined BSP_CONFIG_PIN_PB28_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB28_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB28_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB28_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB28_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB28_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB28_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB28_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB28_MODE */
#endif /* BSP_CONFIG_PIN_PB28 */


#if(defined BSP_CONFIG_PIN_PB29)
    GPIO_InitStruct.Pin = GPIO_PIN_29;
    #if(defined BSP_CONFIG_PIN_PB29_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB29_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB29_PULL */

#if(defined BSP_CONFIG_PIN_PB29_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB29_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB29_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB29_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB29_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB29_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB29_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB29_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB29_MODE */
#endif /* BSP_CONFIG_PIN_PB29 */


#if(defined BSP_CONFIG_PIN_PB30)
    GPIO_InitStruct.Pin = GPIO_PIN_30;
    #if(defined BSP_CONFIG_PIN_PB30_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB30_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB30_PULL */

#if(defined BSP_CONFIG_PIN_PB30_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB30_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB30_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB30_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB30_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB30_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB30_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB30_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB30_MODE */
#endif /* BSP_CONFIG_PIN_PB30 */


#if(defined BSP_CONFIG_PIN_PB31)
    GPIO_InitStruct.Pin = GPIO_PIN_31;
    #if(defined BSP_CONFIG_PIN_PB31_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PB31_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PB31_PULL */

#if(defined BSP_CONFIG_PIN_PB31_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PB31_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PB31_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PB31_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PB31_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PB31_SPED */
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PB31_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PB31_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PB31_MODE */
#endif /* BSP_CONFIG_PIN_PB31 */





#if(defined BSP_CONFIG_PIN_PC0)
    GPIO_InitStruct.Pin = GPIO_PIN_0;
    #if(defined BSP_CONFIG_PIN_PC0_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC0_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC0_PULL */

#if(defined BSP_CONFIG_PIN_PC0_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC0_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC0_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC0_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC0_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC0_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC0_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC0_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC0_MODE */
#endif /* BSP_CONFIG_PIN_PC0 */


#if(defined BSP_CONFIG_PIN_PC1)
    GPIO_InitStruct.Pin = GPIO_PIN_1;
    #if(defined BSP_CONFIG_PIN_PC1_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC1_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC1_PULL */

#if(defined BSP_CONFIG_PIN_PC1_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC1_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC1_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC1_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC1_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC1_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC1_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC1_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC1_MODE */
#endif /* BSP_CONFIG_PIN_PC1 */


#if(defined BSP_CONFIG_PIN_PC2)
    GPIO_InitStruct.Pin = GPIO_PIN_2;
    #if(defined BSP_CONFIG_PIN_PC2_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC2_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC2_PULL */

#if(defined BSP_CONFIG_PIN_PC2_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC2_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC2_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC2_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC2_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC2_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC2_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC2_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC2_MODE */
#endif /* BSP_CONFIG_PIN_PC2 */


#if(defined BSP_CONFIG_PIN_PC3)
    GPIO_InitStruct.Pin = GPIO_PIN_3;
    #if(defined BSP_CONFIG_PIN_PC3_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC3_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC3_PULL */

#if(defined BSP_CONFIG_PIN_PC3_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC3_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC3_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC3_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC3_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC3_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC3_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC3_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC3_MODE */
#endif /* BSP_CONFIG_PIN_PC3 */


#if(defined BSP_CONFIG_PIN_PC4)
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    #if(defined BSP_CONFIG_PIN_PC4_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC4_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC4_PULL */

#if(defined BSP_CONFIG_PIN_PC4_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC4_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC4_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC4_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC4_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC4_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC4_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC4_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC4_MODE */
#endif /* BSP_CONFIG_PIN_PC4 */


#if(defined BSP_CONFIG_PIN_PC5)
    GPIO_InitStruct.Pin = GPIO_PIN_5;
    #if(defined BSP_CONFIG_PIN_PC5_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC5_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC5_PULL */

#if(defined BSP_CONFIG_PIN_PC5_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC5_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC5_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC5_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC5_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC5_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC5_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC5_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC5_MODE */
#endif /* BSP_CONFIG_PIN_PC5 */


#if(defined BSP_CONFIG_PIN_PC6)
    GPIO_InitStruct.Pin = GPIO_PIN_6;
    #if(defined BSP_CONFIG_PIN_PC6_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC6_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC6_PULL */

#if(defined BSP_CONFIG_PIN_PC6_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC6_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC6_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC6_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC6_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC6_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC6_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC6_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC6_MODE */
#endif /* BSP_CONFIG_PIN_PC6 */


#if(defined BSP_CONFIG_PIN_PC6)
    GPIO_InitStruct.Pin = GPIO_PIN_7;
    #if(defined BSP_CONFIG_PIN_PC6_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC6_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC6_PULL */

#if(defined BSP_CONFIG_PIN_PC6_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC6_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC6_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC6_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC6_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC6_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC6_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC6_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC6_MODE */
#endif /* BSP_CONFIG_PIN_PC6 */


#if(defined BSP_CONFIG_PIN_PC7)
    GPIO_InitStruct.Pin = GPIO_PIN_7;
    #if(defined BSP_CONFIG_PIN_PC7_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC7_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC7_PULL */

#if(defined BSP_CONFIG_PIN_PC7_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC7_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC7_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC7_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC7_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC7_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC7_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC7_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC7_MODE */
#endif /* BSP_CONFIG_PIN_PC7 */


#if(defined BSP_CONFIG_PIN_PC8)
    GPIO_InitStruct.Pin = GPIO_PIN_8;
    #if(defined BSP_CONFIG_PIN_PC8_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC8_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC8_PULL */

#if(defined BSP_CONFIG_PIN_PC8_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC8_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC8_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC8_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC8_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC8_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC8_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC8_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC8_MODE */
#endif /* BSP_CONFIG_PIN_PC8 */


#if(defined BSP_CONFIG_PIN_PC9)
    GPIO_InitStruct.Pin = GPIO_PIN_9;
    #if(defined BSP_CONFIG_PIN_PC9_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC9_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC9_PULL */

#if(defined BSP_CONFIG_PIN_PC9_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC9_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC9_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC9_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC9_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC9_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC9_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC9_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC9_MODE */
#endif /* BSP_CONFIG_PIN_PC9 */


#if(defined BSP_CONFIG_PIN_PC10)
    GPIO_InitStruct.Pin = GPIO_PIN_10;
    #if(defined BSP_CONFIG_PIN_PC10_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC10_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC10_PULL */

#if(defined BSP_CONFIG_PIN_PC10_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC10_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC10_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC10_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC10_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC10_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC10_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC10_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC10_MODE */
#endif /* BSP_CONFIG_PIN_PC10 */


#if(defined BSP_CONFIG_PIN_PC11)
    GPIO_InitStruct.Pin = GPIO_PIN_11;
    #if(defined BSP_CONFIG_PIN_PC11_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC11_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC11_PULL */

#if(defined BSP_CONFIG_PIN_PC11_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC11_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC11_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC11_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC11_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC11_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC11_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC11_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC11_MODE */
#endif /* BSP_CONFIG_PIN_PC11 */


#if(defined BSP_CONFIG_PIN_PC12)
    GPIO_InitStruct.Pin = GPIO_PIN_12;
    #if(defined BSP_CONFIG_PIN_PC12_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC12_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC12_PULL */

#if(defined BSP_CONFIG_PIN_PC12_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC12_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC12_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC12_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC12_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC12_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC12_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC12_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC12_MODE */
#endif /* BSP_CONFIG_PIN_PC12 */


#if(defined BSP_CONFIG_PIN_PC13)
    GPIO_InitStruct.Pin = GPIO_PIN_13;
    #if(defined BSP_CONFIG_PIN_PC13_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC13_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC13_PULL */

#if(defined BSP_CONFIG_PIN_PC13_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC13_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC13_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC13_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC13_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC13_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC13_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC13_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC13_MODE */
#endif /* BSP_CONFIG_PIN_PC13 */


#if(defined BSP_CONFIG_PIN_PC14)
    GPIO_InitStruct.Pin = GPIO_PIN_14;
    #if(defined BSP_CONFIG_PIN_PC14_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC14_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC14_PULL */

#if(defined BSP_CONFIG_PIN_PC14_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC14_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC14_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC14_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC14_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC14_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC14_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC14_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC14_MODE */
#endif /* BSP_CONFIG_PIN_PC14 */


#if(defined BSP_CONFIG_PIN_PC15)
    GPIO_InitStruct.Pin = GPIO_PIN_15;
    #if(defined BSP_CONFIG_PIN_PC15_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC15_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC15_PULL */

#if(defined BSP_CONFIG_PIN_PC15_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC15_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC15_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC15_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC15_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC15_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC15_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC15_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC15_MODE */
#endif /* BSP_CONFIG_PIN_PC15 */


#if(defined BSP_CONFIG_PIN_PC16)
    GPIO_InitStruct.Pin = GPIO_PIN_16;
    #if(defined BSP_CONFIG_PIN_PC16_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC16_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC16_PULL */

#if(defined BSP_CONFIG_PIN_PC16_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC16_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC16_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC16_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC16_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC16_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC16_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC16_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC16_MODE */
#endif /* BSP_CONFIG_PIN_PC16 */


#if(defined BSP_CONFIG_PIN_PC17)
    GPIO_InitStruct.Pin = GPIO_PIN_17;
    #if(defined BSP_CONFIG_PIN_PC17_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC17_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC17_PULL */

#if(defined BSP_CONFIG_PIN_PC17_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC17_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC17_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC17_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC17_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC17_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC17_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC17_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC17_MODE */
#endif /* BSP_CONFIG_PIN_PC17 */


#if(defined BSP_CONFIG_PIN_PC18)
    GPIO_InitStruct.Pin = GPIO_PIN_18;
    #if(defined BSP_CONFIG_PIN_PC18_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC18_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC18_PULL */

#if(defined BSP_CONFIG_PIN_PC18_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC18_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC18_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC18_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC18_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC18_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC18_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC18_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC18_MODE */
#endif /* BSP_CONFIG_PIN_PC18 */


#if(defined BSP_CONFIG_PIN_PC19)
    GPIO_InitStruct.Pin = GPIO_PIN_19;
    #if(defined BSP_CONFIG_PIN_PC19_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC19_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC19_PULL */

#if(defined BSP_CONFIG_PIN_PC19_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC19_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC19_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC19_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC19_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC19_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC19_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC19_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC19_MODE */
#endif /* BSP_CONFIG_PIN_PC19 */


#if(defined BSP_CONFIG_PIN_PC20)
    GPIO_InitStruct.Pin = GPIO_PIN_20;
    #if(defined BSP_CONFIG_PIN_PC20_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC20_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC20_PULL */

#if(defined BSP_CONFIG_PIN_PC20_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC20_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC20_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC20_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC20_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC20_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC20_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC20_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC20_MODE */
#endif /* BSP_CONFIG_PIN_PC20 */


#if(defined BSP_CONFIG_PIN_PC21)
    GPIO_InitStruct.Pin = GPIO_PIN_21;
    #if(defined BSP_CONFIG_PIN_PC21_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC21_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC21_PULL */

#if(defined BSP_CONFIG_PIN_PC21_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC21_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC21_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC21_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC21_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC21_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC21_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC21_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC21_MODE */
#endif /* BSP_CONFIG_PIN_PC21 */


#if(defined BSP_CONFIG_PIN_PC22)
    GPIO_InitStruct.Pin = GPIO_PIN_22;
    #if(defined BSP_CONFIG_PIN_PC22_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC22_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC22_PULL */

#if(defined BSP_CONFIG_PIN_PC22_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC22_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC22_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC22_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC22_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC22_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC22_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC22_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC22_MODE */
#endif /* BSP_CONFIG_PIN_PC22 */


#if(defined BSP_CONFIG_PIN_PC23)
    GPIO_InitStruct.Pin = GPIO_PIN_23;
    #if(defined BSP_CONFIG_PIN_PC23_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC23_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC23_PULL */

#if(defined BSP_CONFIG_PIN_PC23_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC23_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC23_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC23_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC23_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC23_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC23_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC23_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC23_MODE */
#endif /* BSP_CONFIG_PIN_PC23 */


#if(defined BSP_CONFIG_PIN_PC24)
    GPIO_InitStruct.Pin = GPIO_PIN_24;
    #if(defined BSP_CONFIG_PIN_PC24_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC24_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC24_PULL */

#if(defined BSP_CONFIG_PIN_PC24_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC24_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC24_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC24_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC24_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC24_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC24_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC24_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC24_MODE */
#endif /* BSP_CONFIG_PIN_PC24 */


#if(defined BSP_CONFIG_PIN_PC25)
    GPIO_InitStruct.Pin = GPIO_PIN_25;
    #if(defined BSP_CONFIG_PIN_PC25_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC25_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC25_PULL */

#if(defined BSP_CONFIG_PIN_PC25_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC25_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC25_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC25_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC25_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC25_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC25_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC25_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC25_MODE */
#endif /* BSP_CONFIG_PIN_PC25 */


#if(defined BSP_CONFIG_PIN_PC26)
    GPIO_InitStruct.Pin = GPIO_PIN_26;
    #if(defined BSP_CONFIG_PIN_PC26_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC26_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC26_PULL */

#if(defined BSP_CONFIG_PIN_PC26_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC26_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC26_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC26_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC26_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC26_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC26_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC26_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC26_MODE */
#endif /* BSP_CONFIG_PIN_PC26 */


#if(defined BSP_CONFIG_PIN_PC27)
    GPIO_InitStruct.Pin = GPIO_PIN_27;
    #if(defined BSP_CONFIG_PIN_PC27_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC27_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC27_PULL */

#if(defined BSP_CONFIG_PIN_PC27_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC27_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC27_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC27_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC27_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC27_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC27_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC27_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC27_MODE */
#endif /* BSP_CONFIG_PIN_PC27 */


#if(defined BSP_CONFIG_PIN_PC28)
    GPIO_InitStruct.Pin = GPIO_PIN_28;
    #if(defined BSP_CONFIG_PIN_PC28_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC28_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC28_PULL */

#if(defined BSP_CONFIG_PIN_PC28_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC28_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC28_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC28_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC28_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC28_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC28_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC28_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC28_MODE */
#endif /* BSP_CONFIG_PIN_PC28 */


#if(defined BSP_CONFIG_PIN_PC29)
    GPIO_InitStruct.Pin = GPIO_PIN_29;
    #if(defined BSP_CONFIG_PIN_PC29_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC29_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC29_PULL */

#if(defined BSP_CONFIG_PIN_PC29_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC29_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC29_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC29_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC29_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC29_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC29_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC29_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC29_MODE */
#endif /* BSP_CONFIG_PIN_PC29 */


#if(defined BSP_CONFIG_PIN_PC30)
    GPIO_InitStruct.Pin = GPIO_PIN_30;
    #if(defined BSP_CONFIG_PIN_PC30_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC30_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC30_PULL */

#if(defined BSP_CONFIG_PIN_PC30_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC30_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC30_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC30_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC30_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC30_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC30_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC30_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC30_MODE */
#endif /* BSP_CONFIG_PIN_PC30 */


#if(defined BSP_CONFIG_PIN_PC31)
    GPIO_InitStruct.Pin = GPIO_PIN_31;
    #if(defined BSP_CONFIG_PIN_PC31_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PC31_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PC31_PULL */

#if(defined BSP_CONFIG_PIN_PC31_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PC31_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PC31_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PC31_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PC31_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PC31_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PC31_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PC31_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PC31_MODE */
#endif /* BSP_CONFIG_PIN_PC31 */




#if(defined BSP_CONFIG_PIN_PD0)
    GPIO_InitStruct.Pin = GPIO_PIN_0;
    #if(defined BSP_CONFIG_PIN_PD0_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD0_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD0_PULL */

#if(defined BSP_CONFIG_PIN_PD0_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD0_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD0_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD0_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD0_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD0_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD0_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD0_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD0_MODE */
#endif /* BSP_CONFIG_PIN_PD0 */


#if(defined BSP_CONFIG_PIN_PD1)
    GPIO_InitStruct.Pin = GPIO_PIN_1;
    #if(defined BSP_CONFIG_PIN_PD1_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD1_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD1_PULL */

#if(defined BSP_CONFIG_PIN_PD1_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD1_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD1_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD1_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD1_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD1_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD1_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD1_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD1_MODE */
#endif /* BSP_CONFIG_PIN_PD1 */


#if(defined BSP_CONFIG_PIN_PD2)
    GPIO_InitStruct.Pin = GPIO_PIN_2;
    #if(defined BSP_CONFIG_PIN_PD2_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD2_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD2_PULL */

#if(defined BSP_CONFIG_PIN_PD2_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD2_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD2_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD2_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD2_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD2_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD2_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD2_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD2_MODE */
#endif /* BSP_CONFIG_PIN_PD2 */


#if(defined BSP_CONFIG_PIN_PD3)
    GPIO_InitStruct.Pin = GPIO_PIN_3;
    #if(defined BSP_CONFIG_PIN_PD3_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD3_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD3_PULL */

#if(defined BSP_CONFIG_PIN_PD3_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD3_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD3_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD3_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD3_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD3_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD3_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD3_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD3_MODE */
#endif /* BSP_CONFIG_PIN_PD3 */


#if(defined BSP_CONFIG_PIN_PD4)
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    #if(defined BSP_CONFIG_PIN_PD4_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD4_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD4_PULL */

#if(defined BSP_CONFIG_PIN_PD4_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD4_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD4_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD4_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD4_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD4_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD4_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD4_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD4_MODE */
#endif /* BSP_CONFIG_PIN_PD4 */


#if(defined BSP_CONFIG_PIN_PD5)
    GPIO_InitStruct.Pin = GPIO_PIN_5;
    #if(defined BSP_CONFIG_PIN_PD5_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD5_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD5_PULL */

#if(defined BSP_CONFIG_PIN_PD5_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD5_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD5_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD5_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD5_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD5_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD5_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD5_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD5_MODE */
#endif /* BSP_CONFIG_PIN_PD5 */


#if(defined BSP_CONFIG_PIN_PD6)
    GPIO_InitStruct.Pin = GPIO_PIN_6;
    #if(defined BSP_CONFIG_PIN_PD6_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD6_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD6_PULL */

#if(defined BSP_CONFIG_PIN_PD6_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD6_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD6_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD6_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD6_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD6_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD6_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD6_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD6_MODE */
#endif /* BSP_CONFIG_PIN_PD6 */


#if(defined BSP_CONFIG_PIN_PD6)
    GPIO_InitStruct.Pin = GPIO_PIN_7;
    #if(defined BSP_CONFIG_PIN_PD6_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD6_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD6_PULL */

#if(defined BSP_CONFIG_PIN_PD6_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD6_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD6_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD6_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD6_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD6_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD6_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD6_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD6_MODE */
#endif /* BSP_CONFIG_PIN_PD6 */


#if(defined BSP_CONFIG_PIN_PD7)
    GPIO_InitStruct.Pin = GPIO_PIN_7;
    #if(defined BSP_CONFIG_PIN_PD7_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD7_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD7_PULL */

#if(defined BSP_CONFIG_PIN_PD7_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD7_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD7_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD7_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD7_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD7_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD7_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD7_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD7_MODE */
#endif /* BSP_CONFIG_PIN_PD7 */


#if(defined BSP_CONFIG_PIN_PD8)
    GPIO_InitStruct.Pin = GPIO_PIN_8;
    #if(defined BSP_CONFIG_PIN_PD8_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD8_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD8_PULL */

#if(defined BSP_CONFIG_PIN_PD8_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD8_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD8_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD8_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD8_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD8_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD8_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD8_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD8_MODE */
#endif /* BSP_CONFIG_PIN_PD8 */


#if(defined BSP_CONFIG_PIN_PD9)
    GPIO_InitStruct.Pin = GPIO_PIN_9;
    #if(defined BSP_CONFIG_PIN_PD9_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD9_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD9_PULL */

#if(defined BSP_CONFIG_PIN_PD9_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD9_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD9_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD9_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD9_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD9_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD9_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD9_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD9_MODE */
#endif /* BSP_CONFIG_PIN_PD9 */


#if(defined BSP_CONFIG_PIN_PD10)
    GPIO_InitStruct.Pin = GPIO_PIN_10;
    #if(defined BSP_CONFIG_PIN_PD10_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD10_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD10_PULL */

#if(defined BSP_CONFIG_PIN_PD10_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD10_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD10_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD10_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD10_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD10_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD10_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD10_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD10_MODE */
#endif /* BSP_CONFIG_PIN_PD10 */


#if(defined BSP_CONFIG_PIN_PD11)
    GPIO_InitStruct.Pin = GPIO_PIN_11;
    #if(defined BSP_CONFIG_PIN_PD11_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD11_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD11_PULL */

#if(defined BSP_CONFIG_PIN_PD11_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD11_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD11_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD11_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD11_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD11_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD11_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD11_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD11_MODE */
#endif /* BSP_CONFIG_PIN_PD11 */


#if(defined BSP_CONFIG_PIN_PD12)
    GPIO_InitStruct.Pin = GPIO_PIN_12;
    #if(defined BSP_CONFIG_PIN_PD12_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD12_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD12_PULL */

#if(defined BSP_CONFIG_PIN_PD12_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD12_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD12_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD12_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD12_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD12_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD12_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD12_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD12_MODE */
#endif /* BSP_CONFIG_PIN_PD12 */


#if(defined BSP_CONFIG_PIN_PD13)
    GPIO_InitStruct.Pin = GPIO_PIN_13;
    #if(defined BSP_CONFIG_PIN_PD13_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD13_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD13_PULL */

#if(defined BSP_CONFIG_PIN_PD13_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD13_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD13_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD13_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD13_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD13_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD13_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD13_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD13_MODE */
#endif /* BSP_CONFIG_PIN_PD13 */


#if(defined BSP_CONFIG_PIN_PD14)
    GPIO_InitStruct.Pin = GPIO_PIN_14;
    #if(defined BSP_CONFIG_PIN_PD14_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD14_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD14_PULL */

#if(defined BSP_CONFIG_PIN_PD14_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD14_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD14_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD14_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD14_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD14_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD14_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD14_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD14_MODE */
#endif /* BSP_CONFIG_PIN_PD14 */


#if(defined BSP_CONFIG_PIN_PD15)
    GPIO_InitStruct.Pin = GPIO_PIN_15;
    #if(defined BSP_CONFIG_PIN_PD15_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD15_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD15_PULL */

#if(defined BSP_CONFIG_PIN_PD15_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD15_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD15_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD15_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD15_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD15_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD15_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD15_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD15_MODE */
#endif /* BSP_CONFIG_PIN_PD15 */


#if(defined BSP_CONFIG_PIN_PD16)
    GPIO_InitStruct.Pin = GPIO_PIN_16;
    #if(defined BSP_CONFIG_PIN_PD16_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD16_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD16_PULL */

#if(defined BSP_CONFIG_PIN_PD16_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD16_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD16_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD16_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD16_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD16_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD16_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD16_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD16_MODE */
#endif /* BSP_CONFIG_PIN_PD16 */


#if(defined BSP_CONFIG_PIN_PD17)
    GPIO_InitStruct.Pin = GPIO_PIN_17;
    #if(defined BSP_CONFIG_PIN_PD17_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD17_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD17_PULL */

#if(defined BSP_CONFIG_PIN_PD17_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD17_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD17_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD17_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD17_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD17_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD17_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD17_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD17_MODE */
#endif /* BSP_CONFIG_PIN_PD17 */


#if(defined BSP_CONFIG_PIN_PD18)
    GPIO_InitStruct.Pin = GPIO_PIN_18;
    #if(defined BSP_CONFIG_PIN_PD18_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD18_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD18_PULL */

#if(defined BSP_CONFIG_PIN_PD18_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD18_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD18_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD18_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD18_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD18_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD18_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD18_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD18_MODE */
#endif /* BSP_CONFIG_PIN_PD18 */


#if(defined BSP_CONFIG_PIN_PD19)
    GPIO_InitStruct.Pin = GPIO_PIN_19;
    #if(defined BSP_CONFIG_PIN_PD19_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD19_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD19_PULL */

#if(defined BSP_CONFIG_PIN_PD19_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD19_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD19_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD19_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD19_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD19_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD19_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD19_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD19_MODE */
#endif /* BSP_CONFIG_PIN_PD19 */


#if(defined BSP_CONFIG_PIN_PD20)
    GPIO_InitStruct.Pin = GPIO_PIN_20;
    #if(defined BSP_CONFIG_PIN_PD20_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD20_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD20_PULL */

#if(defined BSP_CONFIG_PIN_PD20_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD20_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD20_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD20_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD20_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD20_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD20_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD20_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD20_MODE */
#endif /* BSP_CONFIG_PIN_PD20 */


#if(defined BSP_CONFIG_PIN_PD21)
    GPIO_InitStruct.Pin = GPIO_PIN_21;
    #if(defined BSP_CONFIG_PIN_PD21_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD21_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD21_PULL */

#if(defined BSP_CONFIG_PIN_PD21_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD21_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD21_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD21_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD21_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD21_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD21_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD21_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD21_MODE */
#endif /* BSP_CONFIG_PIN_PD21 */


#if(defined BSP_CONFIG_PIN_PD22)
    GPIO_InitStruct.Pin = GPIO_PIN_22;
    #if(defined BSP_CONFIG_PIN_PD22_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD22_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD22_PULL */

#if(defined BSP_CONFIG_PIN_PD22_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD22_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD22_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD22_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD22_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD22_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD22_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD22_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD22_MODE */
#endif /* BSP_CONFIG_PIN_PD22 */


#if(defined BSP_CONFIG_PIN_PD23)
    GPIO_InitStruct.Pin = GPIO_PIN_23;
    #if(defined BSP_CONFIG_PIN_PD23_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD23_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD23_PULL */

#if(defined BSP_CONFIG_PIN_PD23_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD23_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD23_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD23_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD23_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD23_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD23_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD23_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD23_MODE */
#endif /* BSP_CONFIG_PIN_PD23 */


#if(defined BSP_CONFIG_PIN_PD24)
    GPIO_InitStruct.Pin = GPIO_PIN_24;
    #if(defined BSP_CONFIG_PIN_PD24_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD24_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD24_PULL */

#if(defined BSP_CONFIG_PIN_PD24_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD24_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD24_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD24_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD24_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD24_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD24_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD24_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD24_MODE */
#endif /* BSP_CONFIG_PIN_PD24 */


#if(defined BSP_CONFIG_PIN_PD25)
    GPIO_InitStruct.Pin = GPIO_PIN_25;
    #if(defined BSP_CONFIG_PIN_PD25_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD25_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD25_PULL */

#if(defined BSP_CONFIG_PIN_PD25_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD25_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD25_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD25_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD25_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD25_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD25_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD25_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD25_MODE */
#endif /* BSP_CONFIG_PIN_PD25 */


#if(defined BSP_CONFIG_PIN_PD26)
    GPIO_InitStruct.Pin = GPIO_PIN_26;
    #if(defined BSP_CONFIG_PIN_PD26_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD26_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD26_PULL */

#if(defined BSP_CONFIG_PIN_PD26_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD26_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD26_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD26_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD26_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD26_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD26_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD26_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD26_MODE */
#endif /* BSP_CONFIG_PIN_PD26 */


#if(defined BSP_CONFIG_PIN_PD27)
    GPIO_InitStruct.Pin = GPIO_PIN_27;
    #if(defined BSP_CONFIG_PIN_PD27_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD27_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD27_PULL */

#if(defined BSP_CONFIG_PIN_PD27_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD27_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD27_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD27_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD27_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD27_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD27_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD27_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD27_MODE */
#endif /* BSP_CONFIG_PIN_PD27 */


#if(defined BSP_CONFIG_PIN_PD28)
    GPIO_InitStruct.Pin = GPIO_PIN_28;
    #if(defined BSP_CONFIG_PIN_PD28_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD28_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD28_PULL */

#if(defined BSP_CONFIG_PIN_PD28_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD28_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD28_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD28_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD28_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD28_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD28_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD28_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD28_MODE */
#endif /* BSP_CONFIG_PIN_PD28 */


#if(defined BSP_CONFIG_PIN_PD29)
    GPIO_InitStruct.Pin = GPIO_PIN_29;
    #if(defined BSP_CONFIG_PIN_PD29_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD29_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD29_PULL */

#if(defined BSP_CONFIG_PIN_PD29_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD29_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD29_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD29_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD29_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD29_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD29_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD29_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD29_MODE */
#endif /* BSP_CONFIG_PIN_PD29 */


#if(defined BSP_CONFIG_PIN_PD30)
    GPIO_InitStruct.Pin = GPIO_PIN_30;
    #if(defined BSP_CONFIG_PIN_PD30_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD30_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD30_PULL */

#if(defined BSP_CONFIG_PIN_PD30_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD30_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD30_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD30_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD30_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD30_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD30_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD30_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD30_MODE */
#endif /* BSP_CONFIG_PIN_PD30 */


#if(defined BSP_CONFIG_PIN_PD31)
    GPIO_InitStruct.Pin = GPIO_PIN_31;
    #if(defined BSP_CONFIG_PIN_PD31_PULL_NO)
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    #elif(defined BSP_CONFIG_PIN_PD31_PULL_UP)
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    #else
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    #endif /* BSP_CONFIG_PIN_PD31_PULL */

#if(defined BSP_CONFIG_PIN_PD31_INPUT)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
#elif(defined BSP_CONFIG_PIN_PD31_OUTPUT)
    #if(defined BSP_CONFIG_PIN_PD31_OUTPUT_MODE_PUSH_PULL)
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    #else
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    #endif /* BSP_CONFIG_PIN_PD31_OUTPUT_MODE */

    #if(defined BSP_CONFIG_PIN_PD31_OUTPUT_SPEED_LOW)
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    #else
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    #endif /* BSP_CONFIG_PIN_PD31_SPED */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    #if(defined BSP_CONFIG_PIN_PD31_OUTPUT_LVL_LOW)
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    #else
    HAL_GPIO_WritePin(GPIOC, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    #endif /* BSP_CONFIG_PIN_PD31_OUTPUT_LVL_LOW */
#endif /* BSP_CONFIG_PIN_PD31_MODE */
#endif /* BSP_CONFIG_PIN_PD31 */
	return 0;
}

#endif /* BSP_CONFIG_GPIO_PIN */
