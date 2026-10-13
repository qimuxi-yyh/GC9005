/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-10-09     huyt       the first version
 */
#include "gc90xx_hal.h"


#if(defined LIB_WLAN_USING_HUGEIC || defined LIB_WLAN_USING_AIC8800M40 || defined LIB_WLAN_USING_AIC8800D40L || defined LIB_WLAN_USING_FEASYCOM)
extern void mdelay(unsigned long msecs);
int board_lvl_prev_op_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    HAL_GPIO_StructInit(&GPIO_InitStruct);

#ifdef LIB_WLAN_USING_HUGEIC
    /* TXW901 wlan en */
#endif /* LIB_WLAN_USING_FEASYCOM */

#ifdef LIB_WLAN_USING_AIC8800M40
    /* AIC8800M40 wlan en */
    GPIO_InitStruct.Pin = GPIO_PIN_2;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    mdelay(500);
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
#endif /* LIB_WLAN_USING_AIC8800M40 */

#ifdef LIB_WLAN_USING_AIC8800D40L
    /* AIC8800D40L wlan en */
    GPIO_InitStruct.Pin = GPIO_PIN_26;
    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOD, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    mdelay(500);
    HAL_GPIO_WritePin(GPIOD, GPIO_InitStruct.Pin, GPIO_PIN_SET);
#endif /* LIB_WLAN_USING_AIC8800D40L */

#ifdef LIB_WLAN_USING_FEASYCOM
    /* FEASYCOM wlan en */
//    GPIO_InitStruct.Pin = GPIO_PIN_17;
//    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
//    HAL_GPIO_WritePin(GPIOD, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
//    mdelay(500);
//    HAL_GPIO_WritePin(GPIOD, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    GPIO_InitStruct.Pin = GPIO_PIN_2;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    mdelay(500);
    HAL_GPIO_WritePin(GPIOA, GPIO_InitStruct.Pin, GPIO_PIN_SET);
#endif /* LIB_WLAN_USING_FEASYCOM */
}
INIT_PREV_EXPORT(board_lvl_prev_op_init);
#endif /* LIB_WLAN_USING_FEASYCOM || defined LIB_WLAN_USING_HUGEIC */
