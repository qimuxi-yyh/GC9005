/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-24     huyt       the first version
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


#ifdef BSP_CONFIG_I2C0
int test_bsp_i2c(int argc, char *argv[])
{
    I2C_HandleTypeDef *hi2c = BSP_get_i2c0_handle();
    uint8_t data[64];
    for (int i = 0; i < 64; ++i) {
        data[i] = i + 1;
    }
    if(HAL_I2C_Master_Transmit(hi2c, 0x79, data, sizeof(data), HAL_MAX_DELAY) == HAL_OK) {
#ifdef SYSTEM_RTTHREAD
        rt_kprintf("I2C Master Transmit Success.\n");
#else
        printf("I2C Master Transmit Success.\n");
#endif
    } else {
#ifdef SYSTEM_RTTHREAD
        rt_kprintf("I2C Master Transmit Fail.\n");
#else
        printf("I2C Master Transmit Fail.\n");
#endif
    }
    return 0;
}
#ifdef SYSTEM_RTTHREAD
MSH_CMD_EXPORT(test_bsp_i2c, bsp config test i2c);
#endif /* SYSTEM_RTTHREAD */
#endif /* BSP_CONFIG_I2C0 */
