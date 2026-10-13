/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-30     huyt       the first version
 */
#include <gc90xx_hal.h>
#include <gc90xx_hal_conf.h>
#include <bsp_include.h>
#include <bsp_def.h>
#if(defined BSP_CONFIG_CHIP_GC9005 && defined SYSTEM_RTTHREAD)
#include <rtthread.h>
#include <rtdevice.h>
#elif(defined BSP_CONFIG_CHIP_GC9002)
#include "csi_config.h"
#if(defined CONFIG_KERNEL_FREERTOS && CONFIG_KERNEL_FREERTOS == 1U)
#include "FreeRTOS.h"
#include "task.h"
#endif /* CONFIG_KERNEL_FREERTOS */
#include <csi_common.h>
#include <csi_irq.h>
#endif /* BSP_CONFIG_CHIP_GC9005 && SYSTEM_RTTHREAD */


#ifdef BSP_CONFIG_CANFD0
int test_bsp_canfd(int argc, char *argv[])
{
    CANFD_MsgTypeDef tx_msg;
    CANFD_FilterTypeDef filter;
    CANFD_HandleTypeDef *hcanfd = BSP_get_canfd0_handle();

    /* CANFD 筛选器初始化 */
    filter.FilterId = 0x88;
    filter.FilterMaskId = 0xFFFFFFFF;
    filter.FilterBank = CANFD_ACRAMR_0;         //筛选器组1
    filter.FilterMode = CANFD_Filter_STD_EXT;   //accept both standard and extend frame
    HAL_CANFD_ConfigFilter(hcanfd, &filter);

    tx_msg.StdId = 0x88;
    tx_msg.ExtId = 0x1313;
    tx_msg.DLC = CANFD_DLC_64;
    tx_msg.BRS = CANFD_BRS_Disable;
    tx_msg.FDF = CANFD_Frame_CANFD;
    tx_msg.RTR = CANFD_RTR_DATA;
    tx_msg.IDE = CANFD_ID_STD;
    for (int i = 0; i < 64; ++i) {
        tx_msg.Data[i] = i + 1;
    }
    if(HAL_CANFD_TxPrimaryMessage(hcanfd, &tx_msg, HAL_MAX_DELAY) == HAL_OK)
    {
#ifdef SYSTEM_RTTHREAD
        rt_kprintf("CANFD TX success\n");
#else
        printf("CANFD TX success\n");
#endif
    }
    else
    {
#ifdef SYSTEM_RTTHREAD
        rt_kprintf("CANFD TX error\n");
#else
        printf("CANFD TX error\n");
#endif
    }
    return 0;
}
#ifdef SYSTEM_RTTHREAD
MSH_CMD_EXPORT(test_bsp_canfd, bsp config test canfd);
#endif /* SYSTEM_RTTHREAD */
#endif /* BSP_CONFIG_CANFD0 */
