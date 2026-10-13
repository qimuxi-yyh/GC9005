/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-09     huyt       the first version
 */
#include <gc90xx_hal.h>

#ifdef BSP_CONFIG_SPI

#ifdef BSP_CONFIG_SPI0
static SPI_HandleTypeDef hspi0;
SPI_HandleTypeDef *BSP_get_spi0_handle(void)
{
    return &hspi0;
}
#endif /* BSP_CONFIG_SPI0 */

#ifdef BSP_CONFIG_SPI1
static SPI_HandleTypeDef hspi1;
SPI_HandleTypeDef *BSP_get_spi1_handle(void)
{
    return &hspi1;
}
#endif /* BSP_CONFIG_SPI1 */

#ifdef BSP_CONFIG_SPI2
static SPI_HandleTypeDef hspi2;
SPI_HandleTypeDef *BSP_get_spi2_handle(void)
{
    return &hspi2;
}
#endif /* BSP_CONFIG_SPI2 */

#ifdef BSP_CONFIG_SPI3
static SPI_HandleTypeDef hspi3;
SPI_HandleTypeDef *BSP_get_spi3_handle(void)
{
    return &hspi3;
}
#endif /* BSP_CONFIG_SPI3 */

#ifdef BSP_CONFIG_SPI4
static SPI_HandleTypeDef hspi4;
SPI_HandleTypeDef *BSP_get_spi4_handle(void)
{
    return &hspi4;
}
#endif /* BSP_CONFIG_SPI4 */


static void BSP_HAL_SPI_MspInitCallback(SPI_HandleTypeDef *hspi)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
#if(defined BSP_CONFIG_CHIP_GC9002)
    #ifdef BSP_CONFIG_SPI0
    if (hspi == &hspi0) {
        #if(defined BSP_CONFIG_SPI0_PIN_GROUP_PA9_PA10_PA11_PA12)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF2;
        #ifdef BSP_CONFIG_SPI0_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_12;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12;
        #endif /* BSP_CONFIG_SPI0_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_SPI0_PIN_GROUP_PB10_PB11_PB12_PB13)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        #ifdef BSP_CONFIG_SPI0_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_13;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13;
        #endif /* BSP_CONFIG_SPI0_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif
    }
    #endif /* BSP_CONFIG_SPI0 */

    #ifdef BSP_CONFIG_SPI1
    if (hspi == &hspi1) {
        #if(defined BSP_CONFIG_SPI1_PIN_GROUP_PA18_PA19_PB0_PB1)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_18 | GPIO_PIN_19;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
        #ifdef BSP_CONFIG_SPI1_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_1;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
        #endif /* BSP_CONFIG_SPI1_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_SPI1_PIN_GROUP_PB16_PB17_PB18_PB19)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF4;
        #ifdef BSP_CONFIG_SPI0_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_16 | GPIO_PIN_17 | GPIO_PIN_19;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_16 | GPIO_PIN_17 | GPIO_PIN_18 | GPIO_PIN_19;
        #endif /* BSP_CONFIG_SPI0_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif
    }
    #endif /* BSP_CONFIG_SPI1 */

    #ifdef BSP_CONFIG_SPI2
    if (hspi == &hspi2) {
        #if(defined BSP_CONFIG_SPI2_PIN_GROUP_PB24_PB25_PB26_PB27)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        #ifdef BSP_CONFIG_SPI2_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_24 | GPIO_PIN_26 | GPIO_PIN_27;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_24 | GPIO_PIN_25 | GPIO_PIN_26 | GPIO_PIN_27;
        #endif /* BSP_CONFIG_SPI2_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_SPI2_PIN_GROUP_PB8_PB9_PB10_PB11)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        #ifdef BSP_CONFIG_SPI2_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_10 | GPIO_PIN_11;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11;
        #endif /* BSP_CONFIG_SPI2_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif
    }
    #endif /* BSP_CONFIG_SPI2 */
#elif(defined BSP_CONFIG_CHIP_GC9005)
    #ifdef BSP_CONFIG_SPI0
    if (hspi == &hspi0) {
        #if(defined BSP_CONFIG_SPI0_PIN_GROUP_PB6_PB7_PB8_PB9)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        #ifdef BSP_CONFIG_SPI0_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_8 | GPIO_PIN_9;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9;
        #endif /* BSP_CONFIG_SPI0_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_SPI0_PIN_GROUP_PC16_PC17_PC18_PC19)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        #ifdef BSP_CONFIG_SPI0_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_16 | GPIO_PIN_18 | GPIO_PIN_19;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_16 | GPIO_PIN_17 | GPIO_PIN_18 | GPIO_PIN_19;
        #endif /* BSP_CONFIG_SPI0_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
        #endif
    }
    #endif /* BSP_CONFIG_SPI0 */

    #ifdef BSP_CONFIG_SPI1
    if (hspi == &hspi1) {
        #if(defined BSP_CONFIG_SPI1_PIN_GROUP_PB14_PB15_PB16_PB17)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        #ifdef BSP_CONFIG_SPI1_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_14 | GPIO_PIN_16 | GPIO_PIN_17;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_14 | GPIO_PIN_15 | GPIO_PIN_16 | GPIO_PIN_17;
        #endif /* BSP_CONFIG_SPI1_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_SPI1_PIN_GROUP_PC30_PC31_PB0_PB1)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        #ifdef BSP_CONFIG_SPI1_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_30;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_30 | GPIO_PIN_31;
        #endif /* BSP_CONFIG_SPI1_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif
    }
    #endif /* BSP_CONFIG_SPI1 */

    #ifdef BSP_CONFIG_SPI2
    if (hspi == &hspi2) {
        #if(defined BSP_CONFIG_SPI2_PIN_GROUP_PB24_PB25_PB26_PB27)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        #ifdef BSP_CONFIG_SPI2_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_24 | GPIO_PIN_26 | GPIO_PIN_27;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_24 | GPIO_PIN_25 | GPIO_PIN_26 | GPIO_PIN_27;
        #endif /* BSP_CONFIG_SPI2_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_SPI2_PIN_GROUP_PB8_PB9_PB10_PB11)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        #ifdef BSP_CONFIG_SPI2_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_10 | GPIO_PIN_11;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11;
        #endif /* BSP_CONFIG_SPI2_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif
    }
    #endif /* BSP_CONFIG_SPI2 */

    #ifdef BSP_CONFIG_SPI3
    if (hspi == &hspi3) {
        #if(defined BSP_CONFIG_SPI3_PIN_GROUP_PB28_PB29_PB30_PB31)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        #ifdef BSP_CONFIG_SPI3_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_28 | GPIO_PIN_30 | GPIO_PIN_31;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_28 | GPIO_PIN_29 | GPIO_PIN_30 | GPIO_PIN_31;
        #endif /* BSP_CONFIG_SPI3_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_SPI3_PIN_GROUP_PB12_PB13_PB14_PB15)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        #ifdef BSP_CONFIG_SPI3_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_12 | GPIO_PIN_14 | GPIO_PIN_15;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
        #endif /* BSP_CONFIG_SPI3_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif
    }
    #endif /* BSP_CONFIG_SPI3 */

    #ifdef BSP_CONFIG_SPI4
    if (hspi == &hspi4) {
        #if(defined BSP_CONFIG_SPI4_PIN_GROUP_PB27_PB28_PB29_PB30)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        #ifdef BSP_CONFIG_SPI4_HARD_NSS_SIGNAL_DISABLE
        GPIO_InitStruct.Pin = GPIO_PIN_27 | GPIO_PIN_29 | GPIO_PIN_30;
        #else
        GPIO_InitStruct.Pin = GPIO_PIN_27 | GPIO_PIN_28 | GPIO_PIN_29 | GPIO_PIN_30;
        #endif /* BSP_CONFIG_SPI4_HARD_NSS_SIGNAL_DISABLE */
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif
    }
    #endif /* BSP_CONFIG_SPI4 */
#endif
}

int bsp_spi_config(void)
{
#ifdef BSP_CONFIG_SPI0
    hspi0.Instance = SPI0;
    HAL_SPI_StructInit(&hspi0);
    HAL_SPI_RegisterCallback(&hspi0, HAL_SPI_MSPINIT_CB_ID, BSP_HAL_SPI_MspInitCallback);
    #if(defined BSP_CONFIG_SPI0_MODE_FULL_DUPLEX_MASTER)
    hspi0.Init.Mode = SPI_MODE_MASTER | SPI_MODE_NORMAL;
    #elif(defined BSP_CONFIG_SPI0_MODE_FULL_DUPLEX_SLAVE)
    hspi0.Init.Mode = SPI_MODE_SLAVE | SPI_MODE_NORMAL;
    #endif /* BSP_CONFIG_SPI0_MODE_FULL_DUPLEX_MASTER */

    #if(defined BSP_CONFIG_SPI0_FRAME_FORMAT_MOTOROLA)
    hspi0.Init.FrameFormat = SPI_FRF_MOTOROLA;
    #endif /* BSP_CONFIG_SPI0_FRAME_FORMAT_MOTOROLA */

    #if(defined BSP_CONFIG_SPI0_DATA_SIZE_8_BITS)
    hspi0.Init.DataSize = SPI_DATASIZE_8BIT;
    #elif(defined BSP_CONFIG_SPI0_DATA_SIZE_16_BITS)
    hspi0.Init.DataSize = SPI_DATASIZE_16BIT;
    #endif /* BSP_CONFIG_SPI0_DATA_SIZE_8_BITS */

    #if(defined BSP_CONFIG_SPI0_AUTO_BAUDRATE_ENABLE)
    if(HAL_RCC_ConfigSPICLK(0, BSP_CONFIG_SPI0_BAUDRATE_MAX_HZ, &hspi0.Init.CPSDVR, &hspi0.Init.SCR) != HAL_OK)
    {
        // not support baudrate value
        while(1);
    }
    #endif /* BSP_CONFIG_SPI0_AUTO_BAUDRATE_ENABLE */

    #if(defined BSP_CONFIG_SPI0_AUTO_BAUDRATE_DISABLE)
    hspi0.Init.CPSDVR = BSP_CONFIG_SPI0_CPSDVR;
    hspi0.Init.SCR = BSP_CONFIG_SPI0_SCR;
    #endif /* BSP_CONFIG_SPI0_AUTO_BAUDRATE_DISABLE */

    #if(defined BSP_CONFIG_SPI0_CPOL_LOW)
    hspi0.Init.SPO = SPI_SPO_LOW;
    #elif(defined BSP_CONFIG_SPI0_CPOL_HIGH)
    hspi0.Init.SPO = SPI_SPO_HIGH;
    #endif /* BSP_CONFIG_SPI0_CPOL_LOW */

    #if(defined BSP_CONFIG_SPI0_CPHA_1_EDGE)
    hspi0.Init.SPH = SPI_SPH_1EDGE;
    #elif(defined BSP_CONFIG_SPI0_CPHA_2_EDGE)
    hspi0.Init.SPH = SPI_SPH_2EDGE;
    #endif /* BSP_CONFIG_SPI0_CPHA_1_EDGE */

    HAL_SPI_Init(&hspi0);
#endif /* BSP_CONFIG_SPI0 */

#ifdef BSP_CONFIG_SPI1
    hspi1.Instance = SPI1;
    HAL_SPI_StructInit(&hspi1);
    HAL_SPI_RegisterCallback(&hspi1, HAL_SPI_MSPINIT_CB_ID, BSP_HAL_SPI_MspInitCallback);
    #if(defined BSP_CONFIG_SPI1_MODE_FULL_DUPLEX_MASTER)
    hspi1.Init.Mode = SPI_MODE_MASTER | SPI_MODE_NORMAL;
    #elif(defined BSP_CONFIG_SPI1_MODE_FULL_DUPLEX_SLAVE)
    hspi1.Init.Mode = SPI_MODE_SLAVE | SPI_MODE_NORMAL;
    #endif /* BSP_CONFIG_SPI1_MODE_FULL_DUPLEX_MASTER */

    #if(defined BSP_CONFIG_SPI1_FRAME_FORMAT_MOTOROLA)
    hspi1.Init.FrameFormat = SPI_FRF_MOTOROLA;
    #endif /* BSP_CONFIG_SPI1_FRAME_FORMAT_MOTOROLA */

    #if(defined BSP_CONFIG_SPI1_DATA_SIZE_8_BITS)
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
    #elif(defined BSP_CONFIG_SPI1_DATA_SIZE_16_BITS)
    hspi1.Init.DataSize = SPI_DATASIZE_16BIT;
    #endif /* BSP_CONFIG_SPI1_DATA_SIZE_8_BITS */

    #if(defined BSP_CONFIG_SPI1_AUTO_BAUDRATE_ENABLE)
    if(HAL_RCC_ConfigSPICLK(1, BSP_CONFIG_SPI1_BAUDRATE_MAX_HZ, &hspi1.Init.CPSDVR, &hspi1.Init.SCR) != HAL_OK)
    {
        // not support baudrate value
        while(1);
    }
    #endif /* BSP_CONFIG_SPI1_AUTO_BAUDRATE_ENABLE */

    #if(defined BSP_CONFIG_SPI1_AUTO_BAUDRATE_DISABLE)
    hspi1.Init.CPSDVR = BSP_CONFIG_SPI1_CPSDVR;
    hspi1.Init.SCR = BSP_CONFIG_SPI1_SCR;
    #endif /* BSP_CONFIG_SPI1_AUTO_BAUDRATE_DISABLE */

    #if(defined BSP_CONFIG_SPI1_CPOL_LOW)
    hspi1.Init.SPO = SPI_SPO_LOW;
    #elif(defined BSP_CONFIG_SPI1_CPOL_HIGH)
    hspi1.Init.SPO = SPI_SPO_HIGH;
    #endif /* BSP_CONFIG_SPI1_CPOL_LOW */

    #if(defined BSP_CONFIG_SPI1_CPHA_1_EDGE)
    hspi1.Init.SPH = SPI_SPH_1EDGE;
    #elif(defined BSP_CONFIG_SPI1_CPHA_2_EDGE)
    hspi1.Init.SPH = SPI_SPH_2EDGE;
    #endif /* BSP_CONFIG_SPI1_CPHA_1_EDGE */

    HAL_SPI_Init(&hspi1);
#endif /* BSP_CONFIG_SPI1 */

#ifdef BSP_CONFIG_SPI2
    hspi2.Instance = SPI2;
    HAL_SPI_StructInit(&hspi2);
    HAL_SPI_RegisterCallback(&hspi2, HAL_SPI_MSPINIT_CB_ID, BSP_HAL_SPI_MspInitCallback);
    #if(defined BSP_CONFIG_SPI2_MODE_FULL_DUPLEX_MASTER)
    hspi2.Init.Mode = SPI_MODE_MASTER | SPI_MODE_NORMAL;
    #elif(defined BSP_CONFIG_SPI2_MODE_FULL_DUPLEX_SLAVE)
    hspi2.Init.Mode = SPI_MODE_SLAVE | SPI_MODE_NORMAL;
    #endif /* BSP_CONFIG_SPI2_MODE_FULL_DUPLEX_MASTER */

    #if(defined BSP_CONFIG_SPI2_FRAME_FORMAT_MOTOROLA)
    hspi2.Init.FrameFormat = SPI_FRF_MOTOROLA;
    #endif /* BSP_CONFIG_SPI2_FRAME_FORMAT_MOTOROLA */

    #if(defined BSP_CONFIG_SPI2_DATA_SIZE_8_BITS)
    hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
    #elif(defined BSP_CONFIG_SPI2_DATA_SIZE_16_BITS)
    hspi2.Init.DataSize = SPI_DATASIZE_16BIT;
    #endif /* BSP_CONFIG_SPI2_DATA_SIZE_8_BITS */

    #if(defined BSP_CONFIG_SPI2_AUTO_BAUDRATE_ENABLE)
    if(HAL_RCC_ConfigSPICLK(2, BSP_CONFIG_SPI2_BAUDRATE_MAX_HZ, &hspi2.Init.CPSDVR, &hspi2.Init.SCR) != HAL_OK)
    {
        // not support baudrate value
        while(1);
    }
    #endif /* BSP_CONFIG_SPI2_AUTO_BAUDRATE_ENABLE */

    #if(defined BSP_CONFIG_SPI2_AUTO_BAUDRATE_DISABLE)
    hspi2.Init.CPSDVR = BSP_CONFIG_SPI2_CPSDVR;
    hspi2.Init.SCR = BSP_CONFIG_SPI2_SCR;
    #endif /* BSP_CONFIG_SPI2_AUTO_BAUDRATE_DISABLE */

    #if(defined BSP_CONFIG_SPI2_CPOL_LOW)
    hspi2.Init.SPO = SPI_SPO_LOW;
    #elif(defined BSP_CONFIG_SPI2_CPOL_HIGH)
    hspi2.Init.SPO = SPI_SPO_HIGH;
    #endif /* BSP_CONFIG_SPI2_CPOL_LOW */

    #if(defined BSP_CONFIG_SPI2_CPHA_1_EDGE)
    hspi2.Init.SPH = SPI_SPH_1EDGE;
    #elif(defined BSP_CONFIG_SPI2_CPHA_2_EDGE)
    hspi2.Init.SPH = SPI_SPH_2EDGE;
    #endif /* BSP_CONFIG_SPI2_CPHA_1_EDGE */

    HAL_SPI_Init(&hspi2);
#endif /* BSP_CONFIG_SPI2 */

#ifdef BSP_CONFIG_SPI3
    hspi3.Instance = SPI3;
    HAL_SPI_StructInit(&hspi3);
    HAL_SPI_RegisterCallback(&hspi3, HAL_SPI_MSPINIT_CB_ID, BSP_HAL_SPI_MspInitCallback);
    #if(defined BSP_CONFIG_SPI3_MODE_FULL_DUPLEX_MASTER)
    hspi3.Init.Mode = SPI_MODE_MASTER | SPI_MODE_NORMAL;
    #elif(defined BSP_CONFIG_SPI3_MODE_FULL_DUPLEX_SLAVE)
    hspi3.Init.Mode = SPI_MODE_SLAVE | SPI_MODE_NORMAL;
    #endif /* BSP_CONFIG_SPI3_MODE_FULL_DUPLEX_MASTER */

    #if(defined BSP_CONFIG_SPI3_FRAME_FORMAT_MOTOROLA)
    hspi3.Init.FrameFormat = SPI_FRF_MOTOROLA;
    #endif /* BSP_CONFIG_SPI3_FRAME_FORMAT_MOTOROLA */

    #if(defined BSP_CONFIG_SPI3_DATA_SIZE_8_BITS)
    hspi3.Init.DataSize = SPI_DATASIZE_8BIT;
    #elif(defined BSP_CONFIG_SPI3_DATA_SIZE_16_BITS)
    hspi3.Init.DataSize = SPI_DATASIZE_16BIT;
    #endif /* BSP_CONFIG_SPI3_DATA_SIZE_8_BITS */

    #if(defined BSP_CONFIG_SPI3_AUTO_BAUDRATE_ENABLE)
    if(HAL_RCC_ConfigSPICLK(3, BSP_CONFIG_SPI3_BAUDRATE_MAX_HZ, &hspi3.Init.CPSDVR, &hspi3.Init.SCR) != HAL_OK)
    {
        // not support baudrate value
        while(1);
    }
    #endif /* BSP_CONFIG_SPI3_AUTO_BAUDRATE_ENABLE */

    #if(defined BSP_CONFIG_SPI3_AUTO_BAUDRATE_DISABLE)
    hspi3.Init.CPSDVR = BSP_CONFIG_SPI3_CPSDVR;
    hspi3.Init.SCR = BSP_CONFIG_SPI3_SCR;
    #endif /* BSP_CONFIG_SPI3_AUTO_BAUDRATE_DISABLE */

    #if(defined BSP_CONFIG_SPI3_CPOL_LOW)
    hspi3.Init.SPO = SPI_SPO_LOW;
    #elif(defined BSP_CONFIG_SPI3_CPOL_HIGH)
    hspi3.Init.SPO = SPI_SPO_HIGH;
    #endif /* BSP_CONFIG_SPI3_CPOL_LOW */

    #if(defined BSP_CONFIG_SPI3_CPHA_1_EDGE)
    hspi3.Init.SPH = SPI_SPH_1EDGE;
    #elif(defined BSP_CONFIG_SPI3_CPHA_2_EDGE)
    hspi3.Init.SPH = SPI_SPH_2EDGE;
    #endif /* BSP_CONFIG_SPI3_CPHA_1_EDGE */

    HAL_SPI_Init(&hspi3);
#endif /* BSP_CONFIG_SPI3 */

#ifdef BSP_CONFIG_SPI4
    hspi4.Instance = SPI4;
    HAL_SPI_StructInit(&hspi4);
    HAL_SPI_RegisterCallback(&hspi4, HAL_SPI_MSPINIT_CB_ID, BSP_HAL_SPI_MspInitCallback);
    #if(defined BSP_CONFIG_SPI4_MODE_FULL_DUPLEX_MASTER)
    hspi4.Init.Mode = SPI_MODE_MASTER | SPI_MODE_NORMAL;
    #elif(defined BSP_CONFIG_SPI4_MODE_FULL_DUPLEX_SLAVE)
    hspi4.Init.Mode = SPI_MODE_SLAVE | SPI_MODE_NORMAL;
    #endif /* BSP_CONFIG_SPI4_MODE_FULL_DUPLEX_MASTER */

    #if(defined BSP_CONFIG_SPI4_FRAME_FORMAT_MOTOROLA)
    hspi4.Init.FrameFormat = SPI_FRF_MOTOROLA;
    #endif /* BSP_CONFIG_SPI4_FRAME_FORMAT_MOTOROLA */

    #if(defined BSP_CONFIG_SPI4_DATA_SIZE_8_BITS)
    hspi4.Init.DataSize = SPI_DATASIZE_8BIT;
    #elif(defined BSP_CONFIG_SPI4_DATA_SIZE_16_BITS)
    hspi4.Init.DataSize = SPI_DATASIZE_16BIT;
    #endif /* BSP_CONFIG_SPI4_DATA_SIZE_8_BITS */

    #if(defined BSP_CONFIG_SPI4_AUTO_BAUDRATE_ENABLE)
    if(HAL_RCC_ConfigSPICLK(4, BSP_CONFIG_SPI4_BAUDRATE_MAX_HZ, &hspi4.Init.CPSDVR, &hspi4.Init.SCR) != HAL_OK)
    {
        // not support baudrate value
        while(1);
    }
    #endif /* BSP_CONFIG_SPI4_AUTO_BAUDRATE_ENABLE */

    #if(defined BSP_CONFIG_SPI4_AUTO_BAUDRATE_DISABLE)
    hspi4.Init.CPSDVR = BSP_CONFIG_SPI4_CPSDVR;
    hspi4.Init.SCR = BSP_CONFIG_SPI4_SCR;
    #endif /* BSP_CONFIG_SPI4_AUTO_BAUDRATE_DISABLE */

    #if(defined BSP_CONFIG_SPI4_CPOL_LOW)
    hspi4.Init.SPO = SPI_SPO_LOW;
    #elif(defined BSP_CONFIG_SPI4_CPOL_HIGH)
    hspi4.Init.SPO = SPI_SPO_HIGH;
    #endif /* BSP_CONFIG_SPI4_CPOL_LOW */

    #if(defined BSP_CONFIG_SPI4_CPHA_1_EDGE)
    hspi4.Init.SPH = SPI_SPH_1EDGE;
    #elif(defined BSP_CONFIG_SPI4_CPHA_2_EDGE)
    hspi4.Init.SPH = SPI_SPH_2EDGE;
    #endif /* BSP_CONFIG_SPI4_CPHA_1_EDGE */

    HAL_SPI_Init(&hspi4);
#endif /* BSP_CONFIG_SPI4 */
    return 0;
}

#endif /* BSP_CONFIG_SPI */
