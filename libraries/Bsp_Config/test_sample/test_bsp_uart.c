/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-21     huyt       the first version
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


#ifdef BSP_CONFIG_UART0
static UART_HandleTypeDef *huart;

static __ATTRIBUTE_ISR__ void TEST_UARTx_IRQHandler(void)
{
#if(defined BSP_CONFIG_CHIP_GC9005 && defined SYSTEM_RTTHREAD)
    /* enter interrupt */
    rt_interrupt_enter();
#elif(defined BSP_CONFIG_CHIP_GC9002 && !(defined CONFIG_CSI_NON_VECTOR && CONFIG_CSI_NON_VECTOR == 1U))
    CSI_VECTOR_IRQ_ENTER_SP_SWITCH();
#endif /* BSP_CONFIG_CHIP_GC9005 && SYSTEM_RTTHREAD */

    HAL_UART_IRQHandler(huart);
    *(volatile uint32_t *)(GPIOB_BASE + 4*1) = (*(volatile uint32_t *)(GPIOB_BASE + 4*1) & 0x1) ^ 1;

#if(defined BSP_CONFIG_CHIP_GC9005 && defined SYSTEM_RTTHREAD)
    /* leave interrupt */
    rt_interrupt_leave();
#elif(defined BSP_CONFIG_CHIP_GC9002 && !(defined CONFIG_CSI_NON_VECTOR && CONFIG_CSI_NON_VECTOR == 1U))
    CSI_VECTOR_IRQ_EXIT_SP_SWITCH();
#endif /* BSP_CONFIG_CHIP_GC9005 && SYSTEM_RTTHREAD */
}

uint8_t data[4];
void TEST_UART_Callback(UART_HandleTypeDef *huart)
{
    HAL_UART_Receive_IT(huart, data, 1);
    *(volatile uint32_t *)(GPIOB_BASE) = (*(volatile uint32_t *)(GPIOB_BASE) & 0x1) ^ 1;
}

static void test_task0(void *param)
{
    huart = BSP_get_uart0_handle();
    char *str = "Hello test_bsp_uart";
    HAL_UART_RegisterCallback(huart, HAL_UART_RX_COMPLETE_CB_ID, TEST_UART_Callback);
#if(defined BSP_CONFIG_CHIP_GC9005 && defined SYSTEM_RTTHREAD)
    ECLIC_Register_IRQ(UART0_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 1, TEST_UARTx_IRQHandler);
#elif(defined BSP_CONFIG_CHIP_GC9002)
    csi_clic_register_irq(UART0_IRQn, CLIC_VECTOR_INTERRUPT, CLIC_LEVEL_TRIGGER, 2, 1, (void *)TEST_UARTx_IRQHandler);
#endif /* SYSTEM_RTTHREAD */

    HAL_UART_Transmit(huart, (uint8_t *)str, strlen(str), HAL_MAX_DELAY);

    HAL_UART_Receive_IT(huart, data, 1);
    while(1) {
        HAL_UART_Transmit_IT(huart, (uint8_t *)str, strlen(str));
#if(defined SYSTEM_RTTHREAD)
        rt_thread_delay(10);
#elif(defined SYSTEM_FREERTOS)
        csi_kernel_delay(pdMS_TO_TICKS(10));
#endif
    }
}
int test_bsp_uart(int argc, char *argv[])
{
    static char task_flag = 0;
    if(task_flag == 0) {
        task_flag = 1;
#if(defined SYSTEM_RTTHREAD)
        rt_thread_t th = rt_thread_create("task0", test_task0, NULL, 4096, 19, 25);
        if (th) {
            rt_thread_startup(th);
        }
#elif(defined SYSTEM_FREERTOS)
        k_task_handle_t g_uwTask0;
        csi_kernel_task_new((k_task_entry_t)test_task0, "task0", NULL, 25, TIME_QUANTA, NULL, 4096, &g_uwTask0);
        if (g_uwTask0 == NULL) {
            csi_kernel_sched_resume(0);
        }
#endif
    }
    return 0;
}
#ifdef SYSTEM_RTTHREAD
MSH_CMD_EXPORT(test_bsp_uart, bsp config test uart);
#endif /* SYSTEM_RTTHREAD */
#endif /* BSP_CONFIG_UART0 */
