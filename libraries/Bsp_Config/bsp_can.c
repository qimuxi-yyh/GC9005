/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-06-20     huyt       the first version
 */
#include <gc90xx_hal.h>

#ifdef BSP_CONFIG_CAN

#ifdef BSP_CONFIG_CAN0
static CAN_HandleTypeDef hcan0;
CAN_HandleTypeDef *BSP_get_can0_handle(void)
{
    return &hcan0;
}
#endif /* BSP_CONFIG_CAN0 */

#ifdef BSP_CONFIG_CAN1
static CAN_HandleTypeDef hcan1;
CAN_HandleTypeDef *BSP_get_can1_handle(void)
{
    return &hcan1;
}
#endif /* BSP_CONFIG_CAN1 */


static void BSP_HAL_CAN_MspInitCallback(CAN_HandleTypeDef *hcan)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;

#if(defined BSP_CONFIG_CHIP_GC9002)
#elif(defined BSP_CONFIG_CHIP_GC9005)
    #ifdef BSP_CONFIG_CAN0
    if (hcan == &hcan0) {
        #if(defined BSP_CONFIG_CAN0_PIN_GROUP_PC28_PC29)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_28 | GPIO_PIN_29;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_CAN0_PIN_GROUP_PC0_PC1)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
        #endif /* BSP_CONFIG_CAN0_PIN_GROUP_PC28_PC29 */
    }
    #endif /* BSP_CONFIG_CAN0 */

    #ifdef BSP_CONFIG_CAN1
    if (hcan == &hcan1) {
        #if(defined BSP_CONFIG_CAN1_PIN_GROUP_PC30_PC31)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_30 | GPIO_PIN_31;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_CAN1_PIN_GROUP_PC2_PC3)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
        #endif /* BSP_CONFIG_CAN1_PIN_GROUP_PC30_PC31 */
    }
    #endif /* BSP_CONFIG_CAN1 */
#endif
}

int bsp_can_config(void)
{
    {
#ifdef BSP_CONFIG_CAN0
    hcan0.Instance = CAN0;
    HAL_CAN_StructInit(&hcan0);
    #if(defined BSP_CONFIG_CAN0_MODE_NORMAL)
    hcan0.Init.Mode = CAN_MODE_NORMAL;
    #elif(defined BSP_CONFIG_CAN0_MODE_LOOPBACK)
    hcan0.Init.Mode = CAN_MODE_LOOPBACK;
    #elif(defined BSP_CONFIG_CAN0_MODE_SILENT)
    hcan0.Init.Mode = CAN_MODE_Listen_Only;
    #elif(defined BSP_CONFIG_CAN0_MODE_LOOP_WITH_SILENT)
    hcan0.Init.Mode = CAN_MODE_LOOPBACK | CAN_MODE_Listen_Only;
    #endif

    #ifdef BSP_CONFIG_CAN0_AUTO_BAUDRATE
        #if(defined BSP_CONFIG_CAN0_BAUDRATE_10K)
        hcan0.Init.BaudRate = CAN_BaudRate_10k;
        #elif(defined BSP_CONFIG_CAN0_BAUDRATE_20K)
        hcan0.Init.BaudRate = CAN_BaudRate_20k;
        #elif(defined BSP_CONFIG_CAN0_BAUDRATE_40K)
        hcan0.Init.BaudRate = CAN_BaudRate_40k;
        #elif(defined BSP_CONFIG_CAN0_BAUDRATE_50K)
        hcan0.Init.BaudRate = CAN_BaudRate_50k;
        #elif(defined BSP_CONFIG_CAN0_BAUDRATE_80K)
        hcan0.Init.BaudRate = CAN_BaudRate_80k;
        #elif(defined BSP_CONFIG_CAN0_BAUDRATE_100K)
        hcan0.Init.BaudRate = CAN_BaudRate_100k;
        #elif(defined BSP_CONFIG_CAN0_BAUDRATE_125K)
        hcan0.Init.BaudRate = CAN_BaudRate_125k;
        #elif(defined BSP_CONFIG_CAN0_BAUDRATE_200K)
        hcan0.Init.BaudRate = CAN_BaudRate_200k;
        #elif(defined BSP_CONFIG_CAN0_BAUDRATE_250K)
        hcan0.Init.BaudRate = CAN_BaudRate_250k;
        #elif(defined BSP_CONFIG_CAN0_BAUDRATE_400K)
        hcan0.Init.BaudRate = CAN_BaudRate_400k;
        #elif(defined BSP_CONFIG_CAN0_BAUDRATE_500K)
        hcan0.Init.BaudRate = CAN_BaudRate_500k;
        #elif(defined BSP_CONFIG_CAN0_BAUDRATE_800K)
        hcan0.Init.BaudRate = CAN_BaudRate_800k;
        #elif(defined BSP_CONFIG_CAN0_BAUDRATE_1000K)
        hcan0.Init.BaudRate = CAN_BaudRate_1000k;
        #endif
    #endif
    HAL_CAN_Init(&hcan0);
    HAL_CAN_SetBandrateAuto(&hcan0, CAN_BaudRate_50k);
    #ifndef BSP_CONFIG_CAN0_AUTO_BAUDRATE
    // baudRate = CAN_CLK/(2*(1 + BRP)*( 1 + (TSEG1 + 1) + (TSEG2 + 1)))
    CAN_BaudrateTypeDef baudra;
    memcpy(&baudra, &hcan0.Init.timing, sizeof(CAN_BaudrateTypeDef));

    baudra.brp = BSP_CONFIG_CAN0_PRES-1;
#if(defined BSP_CONFIG_CAN0_BIT_SEG1_1T)
    baudra.tSeg_1 = 0;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_2T)
    baudra.tSeg_1 = 1;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_3T)
    baudra.tSeg_1 = 2;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_4T)
    baudra.tSeg_1 = 3;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_5T)
    baudra.tSeg_1 = 4;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_6T)
    baudra.tSeg_1 = 5;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_7T)
    baudra.tSeg_1 = 6;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_8T)
    baudra.tSeg_1 = 7;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_9T)
    baudra.tSeg_1 = 8;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_10T)
    baudra.tSeg_1 = 9;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_11T)
    baudra.tSeg_1 = 10;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_12T)
    baudra.tSeg_1 = 11;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_13T)
    baudra.tSeg_1 = 12;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_14T)
    baudra.tSeg_1 = 13;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_15T)
    baudra.tSeg_1 = 14;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG1_16T)
    baudra.tSeg_1 = 15;
#endif

#if(defined BSP_CONFIG_CAN0_BIT_SEG2_1T)
    baudra.tSeg_2 = 0;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG2_2T)
    baudra.tSeg_2 = 1;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG2_3T)
    baudra.tSeg_2 = 2;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG2_4T)
    baudra.tSeg_2 = 3;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG2_5T)
    baudra.tSeg_2 = 4;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG2_6T)
    baudra.tSeg_2 = 5;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG2_7T)
    baudra.tSeg_2 = 6;
#elif(defined BSP_CONFIG_CAN0_BIT_SEG2_8T)
    baudra.tSeg_2 = 7;
#endif

#if(defined BSP_CONFIG_CAN0_RESYNC_JUMP_WIDTH_1T)
    baudra.tSJW = 0;
#elif(defined BSP_CONFIG_CAN0_RESYNC_JUMP_WIDTH_2T)
    baudra.tSJW = 1;
#elif(defined BSP_CONFIG_CAN0_RESYNC_JUMP_WIDTH_3T)
    baudra.tSJW = 2;
#elif(defined BSP_CONFIG_CAN0_RESYNC_JUMP_WIDTH_4T)
    baudra.tSJW = 3;
#endif

#ifdef BSP_CONFIG_CAN0_SAM_CLASS_A_B
    baudra.SAM = 1;
#else
    baudra.SAM = 0;
#endif /* BSP_CONFIG_CAN0_SAM_CLASS_A_B */

#if(defined BSP_CONFIG_CAN0_CLKOUT_FREQ_OFF)
    baudra.div = CAN_OutClock_OFF;
#elif(defined BSP_CONFIG_CAN0_CLKOUT_FREQ_DIV_2)
    baudra.div = CAN_OutClock_PRE_2;
#elif(defined BSP_CONFIG_CAN0_CLKOUT_FREQ_DIV_4)
    baudra.div = CAN_OutClock_PRE_4;
#elif(defined BSP_CONFIG_CAN0_CLKOUT_FREQ_DIV_6)
    baudra.div = CAN_OutClock_PRE_6;
#elif(defined BSP_CONFIG_CAN0_CLKOUT_FREQ_DIV_8)
    baudra.div = CAN_OutClock_PRE_8;
#elif(defined BSP_CONFIG_CAN0_CLKOUT_FREQ_DIV_10)
    baudra.div = CAN_OutClock_PRE_10;
#elif(defined BSP_CONFIG_CAN0_CLKOUT_FREQ_DIV_12)
    baudra.div = CAN_OutClock_PRE_12;
#elif(defined BSP_CONFIG_CAN0_CLKOUT_FREQ_DIV_14)
    baudra.div = CAN_OutClock_PRE_14;
#elif(defined BSP_CONFIG_CAN0_CLKOUT_FREQ_DIV_1)
    baudra.div = CAN_OutClock_PRE_1;
#endif

    HAL_CAN_SetBandrate(&hcan0, &baudra);
    #endif /* BSP_CONFIG_CAN0_AUTO_BAUDRATE */
#endif
    }


    {
#ifdef BSP_CONFIG_CAN1
    hcan1.Instance = CAN1;
    HAL_CAN_StructInit(&hcan1);
    #if(defined BSP_CONFIG_CAN1_MODE_NORMAL)
    hcan1.Init.Mode = CAN_MODE_NORMAL;
    #elif(defined BSP_CONFIG_CAN1_MODE_LOOPBACK)
    hcan1.Init.Mode = CAN_MODE_LOOPBACK;
    #elif(defined BSP_CONFIG_CAN1_MODE_SILENT)
    hcan1.Init.Mode = CAN_MODE_Listen_Only;
    #elif(defined BSP_CONFIG_CAN1_MODE_LOOP_WITH_SILENT)
    hcan1.Init.Mode = CAN_MODE_LOOPBACK | CAN_MODE_Listen_Only;
    #endif

    #ifdef BSP_CONFIG_CAN1_AUTO_BAUDRATE
        #if(defined BSP_CONFIG_CAN1_BAUDRATE_10K)
        hcan1.Init.BaudRate = CAN_BaudRate_10k;
        #elif(defined BSP_CONFIG_CAN1_BAUDRATE_20K)
        hcan1.Init.BaudRate = CAN_BaudRate_20k;
        #elif(defined BSP_CONFIG_CAN1_BAUDRATE_40K)
        hcan1.Init.BaudRate = CAN_BaudRate_40k;
        #elif(defined BSP_CONFIG_CAN1_BAUDRATE_50K)
        hcan1.Init.BaudRate = CAN_BaudRate_50k;
        #elif(defined BSP_CONFIG_CAN1_BAUDRATE_80K)
        hcan1.Init.BaudRate = CAN_BaudRate_80k;
        #elif(defined BSP_CONFIG_CAN1_BAUDRATE_100K)
        hcan1.Init.BaudRate = CAN_BaudRate_100k;
        #elif(defined BSP_CONFIG_CAN1_BAUDRATE_125K)
        hcan1.Init.BaudRate = CAN_BaudRate_125k;
        #elif(defined BSP_CONFIG_CAN1_BAUDRATE_200K)
        hcan1.Init.BaudRate = CAN_BaudRate_200k;
        #elif(defined BSP_CONFIG_CAN1_BAUDRATE_250K)
        hcan1.Init.BaudRate = CAN_BaudRate_250k;
        #elif(defined BSP_CONFIG_CAN1_BAUDRATE_400K)
        hcan1.Init.BaudRate = CAN_BaudRate_400k;
        #elif(defined BSP_CONFIG_CAN1_BAUDRATE_500K)
        hcan1.Init.BaudRate = CAN_BaudRate_500k;
        #elif(defined BSP_CONFIG_CAN1_BAUDRATE_800K)
        hcan1.Init.BaudRate = CAN_BaudRate_800k;
        #elif(defined BSP_CONFIG_CAN1_BAUDRATE_1000K)
        hcan1.Init.BaudRate = CAN_BaudRate_1000k;
        #endif
    #endif
    HAL_CAN_Init(&hcan1);
    HAL_CAN_SetBandrateAuto(&hcan1, CAN_BaudRate_50k);
    #ifndef BSP_CONFIG_CAN1_AUTO_BAUDRATE
    // baudRate = CAN_CLK/(2*(1 + BRP)*( 1 + (TSEG1 + 1) + (TSEG2 + 1)))
    CAN_BaudrateTypeDef baudra;
    memcpy(&baudra, &hcan1.Init.timing, sizeof(CAN_BaudrateTypeDef));

    baudra.brp = BSP_CONFIG_CAN1_PRES-1;
#if(defined BSP_CONFIG_CAN1_BIT_SEG1_1T)
    baudra.tSeg_1 = 0;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_2T)
    baudra.tSeg_1 = 1;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_3T)
    baudra.tSeg_1 = 2;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_4T)
    baudra.tSeg_1 = 3;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_5T)
    baudra.tSeg_1 = 4;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_6T)
    baudra.tSeg_1 = 5;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_7T)
    baudra.tSeg_1 = 6;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_8T)
    baudra.tSeg_1 = 7;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_9T)
    baudra.tSeg_1 = 8;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_10T)
    baudra.tSeg_1 = 9;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_11T)
    baudra.tSeg_1 = 10;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_12T)
    baudra.tSeg_1 = 11;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_13T)
    baudra.tSeg_1 = 12;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_14T)
    baudra.tSeg_1 = 13;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_15T)
    baudra.tSeg_1 = 14;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG1_16T)
    baudra.tSeg_1 = 15;
#endif

#if(defined BSP_CONFIG_CAN1_BIT_SEG2_1T)
    baudra.tSeg_2 = 0;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG2_2T)
    baudra.tSeg_2 = 1;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG2_3T)
    baudra.tSeg_2 = 2;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG2_4T)
    baudra.tSeg_2 = 3;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG2_5T)
    baudra.tSeg_2 = 4;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG2_6T)
    baudra.tSeg_2 = 5;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG2_7T)
    baudra.tSeg_2 = 6;
#elif(defined BSP_CONFIG_CAN1_BIT_SEG2_8T)
    baudra.tSeg_2 = 7;
#endif

#if(defined BSP_CONFIG_CAN1_RESYNC_JUMP_WIDTH_1T)
    baudra.tSJW = 0;
#elif(defined BSP_CONFIG_CAN1_RESYNC_JUMP_WIDTH_2T)
    baudra.tSJW = 1;
#elif(defined BSP_CONFIG_CAN1_RESYNC_JUMP_WIDTH_3T)
    baudra.tSJW = 2;
#elif(defined BSP_CONFIG_CAN1_RESYNC_JUMP_WIDTH_4T)
    baudra.tSJW = 3;
#endif

#ifdef BSP_CONFIG_CAN1_SAM_CLASS_A_B
    baudra.SAM = 1;
#else
    baudra.SAM = 0;
#endif /* BSP_CONFIG_CAN1_SAM_CLASS_A_B */

#if(defined BSP_CONFIG_CAN1_CLKOUT_FREQ_OFF)
    baudra.div = CAN_OutClock_OFF;
#elif(defined BSP_CONFIG_CAN1_CLKOUT_FREQ_DIV_2)
    baudra.div = CAN_OutClock_PRE_2;
#elif(defined BSP_CONFIG_CAN1_CLKOUT_FREQ_DIV_4)
    baudra.div = CAN_OutClock_PRE_4;
#elif(defined BSP_CONFIG_CAN1_CLKOUT_FREQ_DIV_6)
    baudra.div = CAN_OutClock_PRE_6;
#elif(defined BSP_CONFIG_CAN1_CLKOUT_FREQ_DIV_8)
    baudra.div = CAN_OutClock_PRE_8;
#elif(defined BSP_CONFIG_CAN1_CLKOUT_FREQ_DIV_10)
    baudra.div = CAN_OutClock_PRE_10;
#elif(defined BSP_CONFIG_CAN1_CLKOUT_FREQ_DIV_12)
    baudra.div = CAN_OutClock_PRE_12;
#elif(defined BSP_CONFIG_CAN1_CLKOUT_FREQ_DIV_14)
    baudra.div = CAN_OutClock_PRE_14;
#elif(defined BSP_CONFIG_CAN1_CLKOUT_FREQ_DIV_1)
    baudra.div = CAN_OutClock_PRE_1;
#endif

    HAL_CAN_SetBandrate(&hcan1, &baudra);
    #endif /* BSP_CONFIG_CAN1_AUTO_BAUDRATE */
#endif
    }
    return 0;
}

#endif /* BSP_CONFIG_CAN */
