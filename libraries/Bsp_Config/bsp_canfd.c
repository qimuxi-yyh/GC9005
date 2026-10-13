/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-08     huyt       the first version
 */
#include <gc90xx_hal.h>

#ifdef BSP_CONFIG_CANFD

#ifdef BSP_CONFIG_CANFD0
static CANFD_HandleTypeDef hcanfd0;
CANFD_HandleTypeDef *BSP_get_canfd0_handle(void)
{
    return &hcanfd0;
}
#endif /* BSP_CONFIG_CANFD0 */

#ifdef BSP_CONFIG_CANFD1
static CANFD_HandleTypeDef hcanfd1;
CANFD_HandleTypeDef *BSP_get_canfd1_handle(void)
{
    return &hcanfd1;
}
#endif /* BSP_CONFIG_CANFD1 */


static void BSP_HAL_CANFD_MspInitCallback(CANFD_HandleTypeDef *hcanfd)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;

#if(defined BSP_CONFIG_CHIP_GC9002)
    #ifdef BSP_CONFIG_CANFD0
    if (hcanfd == &hcanfd0) {
        #if(defined BSP_CONFIG_CANFD0_PIN_GROUP_PA6_PA7)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
        GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_CANFD0_PIN_GROUP_PB6_PB7)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_CANFD0_PIN_GROUP_PB18_PB19)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF6;
        GPIO_InitStruct.Pin = GPIO_PIN_18 | GPIO_PIN_19;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif /* BSP_CONFIG_CANFD0_PIN_GROUP_PA6_PA7 */
    }
    #endif /* BSP_CONFIG_CANFD0 */
#elif(defined BSP_CONFIG_CHIP_GC9005)
    #ifdef BSP_CONFIG_CANFD0
    if (hcanfd == &hcanfd0) {
        #if(defined BSP_CONFIG_CANFD0_PIN_GROUP_PA0_PA1)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_CANFD0_PIN_GROUP_PB23_PB24)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_23 | GPIO_PIN_24;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif /* BSP_CONFIG_CANFD0_PIN_GROUP_PA0_PA1 */
    }
    #endif /* BSP_CONFIG_CANFD0 */

    #ifdef BSP_CONFIG_CANFD1
    if (hcanfd == &hcanfd1) {
        #if(defined BSP_CONFIG_CANFD1_PIN_GROUP_PA2_PA3)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

        #elif(defined BSP_CONFIG_CANFD1_PIN_GROUP_PB25_PB26)
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_25 | GPIO_PIN_26;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        #endif /* BSP_CONFIG_CANFD1_PIN_GROUP_PA2_PA3 */
    }
    #endif /* BSP_CONFIG_CANFD1 */
#endif
}

int bsp_canfd_config(void)
{
    /* Baudrate = f_clock/div/(tSeg_1 + tSeg_2_slow)
     * TQ = div/f_clock
     * tSeg_1 [2…65] TQ                     CAN 2.0 bit rate (slow)
     *        [2…65] TQ                     CAN FD nominal bit rate (slow)
     *        [2…17] TQ                     CAN FD data bit rate (fast)
     * tSeg_2_slow [1…8]  TQ tSeg_1 >= tSeg_2_slow+2  CAN 2.0 bit rate (slow)
     *        [1…32] TQ tSeg_1 >= tSeg_2_slow+2  CAN FD nominal bit rate (slow)
     *        [1…8]  TQ tSeg_1 >= tSeg_2_slow+1  CAN FD data bit rate (fast)
     * tSJW   [1…16] TQ tSeg_2_slow >= tSJW      CAN 2.0 bit rate (slow)
     *        [1…16] TQ tSeg_2_slow >= tSJW      CAN FD nominal bit rate (slow)
     *        [1…8]  TQ tSeg_2_slow >= tSJW      CAN FD data bit rate (fast)
     *        it is suggested to set tSeg_1 equal to SSPOFF.
     *        ISO 11898-1:2015 requires to use only F_PRESC(div_fast)=0 or 1 if that TDC is used.
     *        With this requirement CANCTRL is capable of automatically determining a transmitter delay of up to 3 bit times of the fast data bit rate.
     * */
    CANFD_BaudrateTypeDef baudra;

#ifdef BSP_CONFIG_CANFD0
#if(defined BSP_CONFIG_CHIP_GC9002)
    hcanfd0.Instance = CANFD;
#elif(defined BSP_CONFIG_CHIP_GC9005)
    hcanfd0.Instance = CANFD0;
#endif /* BSP_CONFIG_CHIP_GC9002 */
    HAL_CANFD_StructInit(&hcanfd0);
    #if(defined BSP_CONFIG_CANFD0_MODE_NORMAL)
    hcanfd0.Init.Mode = CANFD_Mode_Normal;
    #elif(defined BSP_CONFIG_CANFD0_MODE_LOOPBACK_EXT)
    hcanfd0.Init.Mode = CANFD_Mode_LoopbackExternal;
    #elif(defined BSP_CONFIG_CANFD0_MODE_LOOPBACK_EXT)
    hcanfd0.Init.Mode = CANFD_Mode_LoopbackInternal;
    #elif(defined BSP_CONFIG_CANFD0_MODE_SILENT)
    hcanfd0.Init.Mode = CANFD_Mode_Listen_Only;
    #elif(defined BSP_CONFIG_CANFD0_MODE_LOOP_WITH_SILENT)
    hcanfd0.Init.Mode = CANFD_Mode_LOOPBACKANLISTEN;
    #endif

    #ifdef BSP_CONFIG_CANFD0_AUTO_BAUDRATE
        #if(defined BSP_CONFIG_CANFD0_BAUDRATE_SLOW_125K)
        hcanfd0.Init.Baudrate_slow = CANFD_BAUDRATE_125kbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_SLOW_250K)
        hcanfd0.Init.Baudrate_slow = CANFD_BAUDRATE_250kbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_SLOW_500K)
        hcanfd0.Init.Baudrate_slow = CANFD_BAUDRATE_500kbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_SLOW_833K)
        hcanfd0.Init.Baudrate_slow = CANFD_BAUDRATE_833kbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_SLOW_1M)
        hcanfd0.Init.Baudrate_slow = CANFD_BAUDRATE_1mbps;
        #endif

        #if(defined BSP_CONFIG_CANFD0_BAUDRATE_FAST_500K)
        hcanfd0.Init.Baudrate_fast = CANFD_BAUDRATE_500kbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_FAST_833K)
        hcanfd0.Init.Baudrate_fast = CANFD_BAUDRATE_833kbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_FAST_1M)
        hcanfd0.Init.Baudrate_fast = CANFD_BAUDRATE_1mbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_FAST_1538K)
        hcanfd0.Init.Baudrate_fast = CANFD_BAUDRATE_1538kbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_FAST_2M)
        hcanfd0.Init.Baudrate_fast = CANFD_BAUDRATE_2mbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_FAST_3077K)
        hcanfd0.Init.Baudrate_fast = CANFD_BAUDRATE_3077kbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_FAST_4M)
        hcanfd0.Init.Baudrate_fast = CANFD_BAUDRATE_4mbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_FAST_5M)
        hcanfd0.Init.Baudrate_fast = CANFD_BAUDRATE_5mbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_FAST_6667K)
        hcanfd0.Init.Baudrate_fast = CANFD_BAUDRATE_6667kbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_FAST_8M)
        hcanfd0.Init.Baudrate_fast = CANFD_BAUDRATE_8mbps;
        #elif(defined BSP_CONFIG_CANFD0_BAUDRATE_FAST_10M)
        hcanfd0.Init.Baudrate_fast = CANFD_BAUDRATE_10mbps;
        #endif
    #endif
    HAL_CANFD_RegisterCallback(&hcanfd0, HAL_CANFD_MSPINIT_CB_ID, BSP_HAL_CANFD_MspInitCallback);
    HAL_CANFD_Init(&hcanfd0);
    #ifndef BSP_CONFIG_CANFD0_AUTO_BAUDRATE

    baudra.div_slow = BSP_CONFIG_CANFD0_SLOW_PRES;
    baudra.tSeg_1_slow = BSP_CONFIG_CANFD0_SLOW_BIT_SEG1;
    baudra.tSeg_2_slow = BSP_CONFIG_CANFD0_SLOW_BIT_SEG2;
    baudra.tSJW_slow = BSP_CONFIG_CANFD0_SLOW_BIT_SJW;

    baudra.div_fast = BSP_CONFIG_CANFD0_FAST_PRES;
    baudra.tSeg_1_fast = BSP_CONFIG_CANFD0_FAST_BIT_SEG1;
    baudra.tSeg_2_fast = BSP_CONFIG_CANFD0_FAST_BIT_SEG2;
    baudra.tSJW_fast = BSP_CONFIG_CANFD0_FAST_BIT_SJW;
    baudra.ssp_offset = BSP_CONFIG_CANFD0_SSPOFF;

    HAL_CANFD_SetBaudrate(&hcanfd0, &baudra);
    #endif /* BSP_CONFIG_CANFD0_AUTO_BAUDRATE */
#endif


#ifdef BSP_CONFIG_CANFD1
    hcanfd1.Instance = CANFD1;
    HAL_CANFD_StructInit(&hcanfd1);
    #if(defined BSP_CONFIG_CANFD1_MODE_NORMAL)
    hcanfd1.Init.Mode = CANFD_Mode_Normal;
    #elif(defined BSP_CONFIG_CANFD1_MODE_LOOPBACK_EXT)
    hcanfd1.Init.Mode = CANFD_Mode_LoopbackExternal;
    #elif(defined BSP_CONFIG_CANFD1_MODE_LOOPBACK_EXT)
    hcanfd1.Init.Mode = CANFD_Mode_LoopbackInternal;
    #elif(defined BSP_CONFIG_CANFD1_MODE_SILENT)
    hcanfd1.Init.Mode = CANFD_Mode_Listen_Only;
    #elif(defined BSP_CONFIG_CANFD1_MODE_LOOP_WITH_SILENT)
    hcanfd1.Init.Mode = CANFD_Mode_LOOPBACKANLISTEN;
    #endif

    #ifdef BSP_CONFIG_CANFD1_AUTO_BAUDRATE
        #if(defined BSP_CONFIG_CANFD1_BAUDRATE_SLOW_125K)
        hcanfd1.Init.Baudrate_slow = CANFD_BAUDRATE_125kbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_SLOW_250K)
        hcanfd1.Init.Baudrate_slow = CANFD_BAUDRATE_250kbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_SLOW_500K)
        hcanfd1.Init.Baudrate_slow = CANFD_BAUDRATE_500kbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_SLOW_833K)
        hcanfd1.Init.Baudrate_slow = CANFD_BAUDRATE_833kbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_SLOW_1M)
        hcanfd1.Init.Baudrate_slow = CANFD_BAUDRATE_1mbps;
        #endif

        #if(defined BSP_CONFIG_CANFD1_BAUDRATE_FAST_500K)
        hcanfd1.Init.Baudrate_fast = CANFD_BAUDRATE_500kbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_FAST_833K)
        hcanfd1.Init.Baudrate_fast = CANFD_BAUDRATE_833kbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_FAST_1M)
        hcanfd1.Init.Baudrate_fast = CANFD_BAUDRATE_1mbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_FAST_1538K)
        hcanfd1.Init.Baudrate_fast = CANFD_BAUDRATE_1538kbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_FAST_2M)
        hcanfd1.Init.Baudrate_fast = CANFD_BAUDRATE_2mbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_FAST_3077K)
        hcanfd1.Init.Baudrate_fast = CANFD_BAUDRATE_3077kbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_FAST_4M)
        hcanfd1.Init.Baudrate_fast = CANFD_BAUDRATE_4mbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_FAST_5M)
        hcanfd1.Init.Baudrate_fast = CANFD_BAUDRATE_5mbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_FAST_6667K)
        hcanfd1.Init.Baudrate_fast = CANFD_BAUDRATE_6667kbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_FAST_8M)
        hcanfd1.Init.Baudrate_fast = CANFD_BAUDRATE_8mbps;
        #elif(defined BSP_CONFIG_CANFD1_BAUDRATE_FAST_10M)
        hcanfd1.Init.Baudrate_fast = CANFD_BAUDRATE_10mbps;
        #endif
    #endif
    HAL_CANFD_RegisterCallback(&hcanfd1, HAL_CANFD_MSPINIT_CB_ID, BSP_HAL_CANFD_MspInitCallback);
    HAL_CANFD_Init(&hcanfd1);
    #ifndef BSP_CONFIG_CANFD1_AUTO_BAUDRATE

    baudra.div_slow = BSP_CONFIG_CANFD1_SLOW_PRES;
    baudra.tSeg_1_slow = BSP_CONFIG_CANFD1_SLOW_BIT_SEG1;
    baudra.tSeg_2_slow = BSP_CONFIG_CANFD1_SLOW_BIT_SEG2;
    baudra.tSJW_slow = BSP_CONFIG_CANFD1_SLOW_BIT_SJW;

    baudra.div_fast = BSP_CONFIG_CANFD1_FAST_PRES;
    baudra.tSeg_1_fast = BSP_CONFIG_CANFD1_FAST_BIT_SEG1;
    baudra.tSeg_2_fast = BSP_CONFIG_CANFD1_FAST_BIT_SEG2;
    baudra.tSJW_fast = BSP_CONFIG_CANFD1_FAST_BIT_SJW;
    baudra.ssp_offset = BSP_CONFIG_CANFD1_SSPOFF;

    HAL_CANFD_SetBaudrate(&hcanfd1, &baudra);
    #endif /* BSP_CONFIG_CANFD1_AUTO_BAUDRATE */
#endif
    return 0;
}

#endif /* BSP_CONFIG_CANFD */
