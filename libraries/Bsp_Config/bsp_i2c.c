/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-10     huyt       the first version
 */
#include <gc90xx_hal.h>

#ifdef BSP_CONFIG_I2C

#ifdef BSP_CONFIG_I2C0
static I2C_HandleTypeDef hi2c0;
I2C_HandleTypeDef *BSP_get_i2c0_handle(void)
{
    return &hi2c0;
}
#endif /* BSP_CONFIG_I2C0 */

#ifdef BSP_CONFIG_I2C1
static I2C_HandleTypeDef hi2c1;
I2C_HandleTypeDef *BSP_get_i2c1_handle(void)
{
    return &hi2c1;
}
#endif /* BSP_CONFIG_I2C1 */

#ifdef BSP_CONFIG_I2C2
static I2C_HandleTypeDef hi2c2;
I2C_HandleTypeDef *BSP_get_i2c2_handle(void)
{
    return &hi2c2;
}
#endif /* BSP_CONFIG_I2C2 */

#ifdef BSP_CONFIG_I2C3
static I2C_HandleTypeDef hi2c3;
I2C_HandleTypeDef *BSP_get_i2c3_handle(void)
{
    return &hi2c3;
}
#endif /* BSP_CONFIG_I2C3 */


static void BSP_HAL_I2C_MspInitCallback(I2C_HandleTypeDef *hi2c)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;

#if(defined BSP_CONFIG_CHIP_GC9002)
    #ifdef BSP_CONFIG_I2C0
    if (hi2c == &hi2c0) {
        #if(defined BSP_CONFIG_I2C0_PIN_GROUP_PB14_PB15)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_14 | GPIO_PIN_15;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif /* BSP_CONFIG_I2C0_PIN_GROUP_PB14_PB15 */
    }
    #endif /* BSP_CONFIG_I2C0 */

    #ifdef BSP_CONFIG_I2C1
    if (hi2c == &hi2c1) {
        #if(defined BSP_CONFIG_I2C1_PIN_GROUP_PA6_PA7)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
        #endif
    }
    #endif /* BSP_CONFIG_I2C1 */
#elif(defined BSP_CONFIG_CHIP_GC9005)
    #ifdef BSP_CONFIG_I2C0
    if (hi2c == &hi2c0) {
        #if(defined BSP_CONFIG_I2C0_PIN_GROUP_PB0_PB1)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_I2C0_PIN_GROUP_PC4_PC5)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
        #endif /* BSP_CONFIG_I2C0_PIN_GROUP_PB0_PB1 */
    }
    #endif /* BSP_CONFIG_I2C0 */

    #ifdef BSP_CONFIG_I2C1
    if (hi2c == &hi2c1) {
        #if(defined BSP_CONFIG_I2C1_PIN_GROUP_PB18_PB19)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_18 | GPIO_PIN_19;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_I2C1_PIN_GROUP_PB2_PB3)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif /* BSP_CONFIG_I2C1_PIN_GROUP_PB18_PB19 */
    }
    #endif /* BSP_CONFIG_I2C1 */

    #ifdef BSP_CONFIG_I2C2
    if (hi2c == &hi2c2) {
        #if(defined BSP_CONFIG_I2C2_PIN_GROUP_PB10_PB11)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF2;
        GPIO_InitStruct.Pin = GPIO_PIN_10 | GPIO_PIN_11;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_I2C2_PIN_GROUP_PB20_PB21)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_20 | GPIO_PIN_21;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif /* BSP_CONFIG_I2C2_PIN_GROUP_PB10_PB11 */
    }
    #endif /* BSP_CONFIG_I2C2 */

    #ifdef BSP_CONFIG_I2C3
    if (hi2c == &hi2c3) {
        #if(defined BSP_CONFIG_I2C3_PIN_GROUP_PC18_PC19)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF2;
        GPIO_InitStruct.Pin = GPIO_PIN_18 | GPIO_PIN_19;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_I2C3_PIN_GROUP_PB2_PB3)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif /* BSP_CONFIG_I2C3_PIN_GROUP_PC18_PC19 */
    }
    #endif /* BSP_CONFIG_I2C3 */
#endif
}

int bsp_i2c_config(void)
{
#ifdef BSP_CONFIG_I2C0
#ifdef BSP_CONFIG_I2C0_MODE_I2C
    hi2c0.Instance = I2C0;
    HAL_I2C_StructInit(&hi2c0);
    HAL_I2C_RegisterCallback(&hi2c0, HAL_I2C_MSPINIT_CB_ID, BSP_HAL_I2C_MspInitCallback);
    #if(defined BSP_CONFIG_I2C0_SPEED_STANDARD)
    hi2c0.Init.Speed = I2C_Speed_Standard;
    #elif(defined BSP_CONFIG_I2C0_SPEED_FAST)
    hi2c0.Init.Speed = I2C_Speed_Fast;
    #elif(defined BSP_CONFIG_I2C0_SPEED_FASTPLUS)
    hi2c0.Init.Speed = I2C_Speed_FastPlus;
    #elif(defined BSP_CONFIG_I2C0_SPEED_HIGH)
    hi2c0.Init.Speed = I2C_Speed_High;
    #endif /* BSP_CONFIG_I2C0_SPEED_STANDARD */

    #if(defined BSP_CONFIG_I2C0_GENERAL_CALL_ADDR_ENABLE)
    hi2c0.Init.GeneralCallEn = I2C_ENABLE;
    #else
    hi2c0.Init.GeneralCallEn = I2C_DISABLE;
    #endif /* BSP_CONFIG_I2C0_GENERAL_CALL_ADDR_ENABLE */

    #if(defined BSP_CONFIG_I2C0_PRI_ADDR_7BIT)
    hi2c0.Init.AddressMode = I2C_AddrMode_7BIT;
    #elif(defined BSP_CONFIG_I2C0_PRI_ADDR_10BIT)
    hi2c0.Init.AddressMode = I2C_AddrMode_10BIT;
    #endif /* BSP_CONFIG_I2C0_PRI_ADDR_7BIT */

    hi2c0.Init.OwnAddress1 = BSP_CONFIG_I2C0_SLAVE_ADDR1;
    #ifdef BSP_CONFIG_I2C0_DUAL_ADDR_ENABLE
    hi2c0.Init.OwnAddress2 = BSP_CONFIG_I2C0_SLAVE_ADDR2;
    #endif /* BSP_CONFIG_I2C0_DUAL_ADDR_ENABLE */

    HAL_I2C_Init(&hi2c0);
#endif /* BSP_CONFIG_I2C0_MODE_I2C */
#endif /* BSP_CONFIG_I2C0 */

#ifdef BSP_CONFIG_I2C1
#ifdef BSP_CONFIG_I2C1_MODE_I2C
    hi2c1.Instance = I2C1;
    HAL_I2C_StructInit(&hi2c1);
    HAL_I2C_RegisterCallback(&hi2c1, HAL_I2C_MSPINIT_CB_ID, BSP_HAL_I2C_MspInitCallback);
    #if(defined BSP_CONFIG_I2C1_SPEED_STANDARD)
    hi2c1.Init.Speed = I2C_Speed_Standard;
    #elif(defined BSP_CONFIG_I2C1_SPEED_FAST)
    hi2c1.Init.Speed = I2C_Speed_Fast;
    #elif(defined BSP_CONFIG_I2C1_SPEED_FASTPLUS)
    hi2c1.Init.Speed = I2C_Speed_FastPlus;
    #elif(defined BSP_CONFIG_I2C1_SPEED_HIGH)
    hi2c1.Init.Speed = I2C_Speed_High;
    #endif /* BSP_CONFIG_I2C1_SPEED_STANDARD */

    #if(defined BSP_CONFIG_I2C1_GENERAL_CALL_ADDR_ENABLE)
    hi2c1.Init.GeneralCallEn = I2C_ENABLE;
    #else
    hi2c1.Init.GeneralCallEn = I2C_DISABLE;
    #endif /* BSP_CONFIG_I2C1_GENERAL_CALL_ADDR_ENABLE */

    #if(defined BSP_CONFIG_I2C1_PRI_ADDR_7BIT)
    hi2c1.Init.AddressMode = I2C_AddrMode_7BIT;
    #elif(defined BSP_CONFIG_I2C1_PRI_ADDR_10BIT)
    hi2c1.Init.AddressMode = I2C_AddrMode_10BIT;
    #endif /* BSP_CONFIG_I2C1_PRI_ADDR_7BIT */

    hi2c1.Init.OwnAddress1 = BSP_CONFIG_I2C1_SLAVE_ADDR1;
    #ifdef BSP_CONFIG_I2C1_DUAL_ADDR_ENABLE
    hi2c1.Init.OwnAddress2 = BSP_CONFIG_I2C1_SLAVE_ADDR2;
    #endif /* BSP_CONFIG_I2C1_DUAL_ADDR_ENABLE */

    HAL_I2C_Init(&hi2c1);
#endif /* BSP_CONFIG_I2C1_MODE_I2C */
#endif /* BSP_CONFIG_I2C1 */

#ifdef BSP_CONFIG_I2C2
#ifdef BSP_CONFIG_I2C2_MODE_I2C
    hi2c2.Instance = I2C2;
    HAL_I2C_StructInit(&hi2c2);
    HAL_I2C_RegisterCallback(&hi2c2, HAL_I2C_MSPINIT_CB_ID, BSP_HAL_I2C_MspInitCallback);
    #if(defined BSP_CONFIG_I2C2_SPEED_STANDARD)
    hi2c2.Init.Speed = I2C_Speed_Standard;
    #elif(defined BSP_CONFIG_I2C2_SPEED_FAST)
    hi2c2.Init.Speed = I2C_Speed_Fast;
    #elif(defined BSP_CONFIG_I2C2_SPEED_FASTPLUS)
    hi2c2.Init.Speed = I2C_Speed_FastPlus;
    #elif(defined BSP_CONFIG_I2C2_SPEED_HIGH)
    hi2c2.Init.Speed = I2C_Speed_High;
    #endif /* BSP_CONFIG_I2C2_SPEED_STANDARD */

    #if(defined BSP_CONFIG_I2C2_GENERAL_CALL_ADDR_ENABLE)
    hi2c2.Init.GeneralCallEn = I2C_ENABLE;
    #else
    hi2c2.Init.GeneralCallEn = I2C_DISABLE;
    #endif /* BSP_CONFIG_I2C2_GENERAL_CALL_ADDR_ENABLE */

    #if(defined BSP_CONFIG_I2C2_PRI_ADDR_7BIT)
    hi2c2.Init.AddressMode = I2C_AddrMode_7BIT;
    #elif(defined BSP_CONFIG_I2C2_PRI_ADDR_10BIT)
    hi2c2.Init.AddressMode = I2C_AddrMode_10BIT;
    #endif /* BSP_CONFIG_I2C2_PRI_ADDR_7BIT */

    hi2c2.Init.OwnAddress1 = BSP_CONFIG_I2C2_SLAVE_ADDR1;
    #ifdef BSP_CONFIG_I2C2_DUAL_ADDR_ENABLE
    hi2c2.Init.OwnAddress2 = BSP_CONFIG_I2C2_SLAVE_ADDR2;
    #endif /* BSP_CONFIG_I2C2_DUAL_ADDR_ENABLE */

    HAL_I2C_Init(&hi2c2);
#endif /* BSP_CONFIG_I2C2_MODE_I2C */
#endif /* BSP_CONFIG_I2C2 */

#ifdef BSP_CONFIG_I2C3
#ifdef BSP_CONFIG_I2C3_MODE_I2C
    hi2c3.Instance = I2C3;
    HAL_I2C_StructInit(&hi2c3);
    HAL_I2C_RegisterCallback(&hi2c3, HAL_I2C_MSPINIT_CB_ID, BSP_HAL_I2C_MspInitCallback);
    #if(defined BSP_CONFIG_I2C3_SPEED_STANDARD)
    hi2c3.Init.Speed = I2C_Speed_Standard;
    #elif(defined BSP_CONFIG_I2C3_SPEED_FAST)
    hi2c3.Init.Speed = I2C_Speed_Fast;
    #elif(defined BSP_CONFIG_I2C3_SPEED_FASTPLUS)
    hi2c3.Init.Speed = I2C_Speed_FastPlus;
    #elif(defined BSP_CONFIG_I2C3_SPEED_HIGH)
    hi2c3.Init.Speed = I2C_Speed_High;
    #endif /* BSP_CONFIG_I2C3_SPEED_STANDARD */

    #if(defined BSP_CONFIG_I2C3_GENERAL_CALL_ADDR_ENABLE)
    hi2c3.Init.GeneralCallEn = I2C_ENABLE;
    #else
    hi2c3.Init.GeneralCallEn = I2C_DISABLE;
    #endif /* BSP_CONFIG_I2C3_GENERAL_CALL_ADDR_ENABLE */

    #if(defined BSP_CONFIG_I2C3_PRI_ADDR_7BIT)
    hi2c3.Init.AddressMode = I2C_AddrMode_7BIT;
    #elif(defined BSP_CONFIG_I2C3_PRI_ADDR_10BIT)
    hi2c3.Init.AddressMode = I2C_AddrMode_10BIT;
    #endif /* BSP_CONFIG_I2C3_PRI_ADDR_7BIT */

    hi2c3.Init.OwnAddress1 = BSP_CONFIG_I2C3_SLAVE_ADDR1;
    #ifdef BSP_CONFIG_I2C3_DUAL_ADDR_ENABLE
    hi2c3.Init.OwnAddress2 = BSP_CONFIG_I2C3_SLAVE_ADDR2;
    #endif /* BSP_CONFIG_I2C3_DUAL_ADDR_ENABLE */

    HAL_I2C_Init(&hi2c3);
#endif /* BSP_CONFIG_I2C3_MODE_I2C */
#endif /* BSP_CONFIG_I2C3 */
    return 0;
}

#endif /* BSP_CONFIG_I2C */
