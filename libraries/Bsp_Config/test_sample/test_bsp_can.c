/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-29     huyt       the first version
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


#ifdef BSP_CONFIG_CAN0
int test_bsp_can(int argc, char *argv[])
{
    CAN_MsgTypeDef tx_msg;
    CAN_FilterTypeDef filter;
    CAN_HandleTypeDef *hcan = BSP_get_can0_handle();
    uint8_t data[64];
    for (int i = 0; i < 64; ++i) {
        data[i] = i + 1;
    }
    /* CAN 筛选器初始化 */
    filter.FilterBank = CAN_ACRAMR_1;               //筛选器组1
    filter.FilterMode = CAN_SingleFilter_Mode;  //单个筛选器
    filter.FilterIdHigh = CAN_GET_EXT_ID_SGL_MSB(0x1414, CAN_RTR_DATA);   //ID 高16位
    filter.FilterIdLow = CAN_GET_EXT_ID_SGL_LSB(0x1414, CAN_RTR_DATA);   //ID 低16位
    filter.FilterMaskIdHigh = 0xFFFF;
    filter.FilterMaskIdLow = 0xFFFF;
    HAL_CAN_ConfigFilter(hcan, &filter);

    tx_msg.DLC = 8;
    tx_msg.ExtId = 0x1414;
    tx_msg.IDE = CAN_ID_EXT;
    tx_msg.RTR = CAN_RTR_DATA;
    tx_msg.Data[0] = 0x12;
    tx_msg.Data[1] = 0x34;
    tx_msg.Data[2] = 0x56;
    tx_msg.Data[3] = 0x78;
    tx_msg.Data[4] = 0x91;
    tx_msg.Data[5] = 0x23;
    tx_msg.Data[6] = 0x45;
    tx_msg.Data[7] = 0x67;
    if(HAL_CAN_TxMessage(hcan, &tx_msg, HAL_MAX_DELAY) == HAL_OK)
    {
#ifdef SYSTEM_RTTHREAD
        rt_kprintf("CAN TX success\n");
#else
        printf("CAN TX success\n");
#endif
    }
    else
    {
#ifdef SYSTEM_RTTHREAD
        rt_kprintf("CAN TX error\n");
#else
        printf("CAN TX error\n");
#endif
    }
    return 0;
}
#ifdef SYSTEM_RTTHREAD
MSH_CMD_EXPORT(test_bsp_can, bsp config test can);
#endif /* SYSTEM_RTTHREAD */
#endif /* BSP_CONFIG_CAN0 */
