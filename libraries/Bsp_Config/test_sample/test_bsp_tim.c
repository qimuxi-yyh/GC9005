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


#ifdef BSP_CONFIG_TIM0
static TIM_HandleTypeDef *htim;
static __ATTRIBUTE_ISR__ void TEST_TIMx_IRQHandler(void)
{
#if(defined BSP_CONFIG_CHIP_GC9005 && defined SYSTEM_RTTHREAD)
    /* enter interrupt */
    rt_interrupt_enter();
#elif(defined BSP_CONFIG_CHIP_GC9002 && !(defined CONFIG_CSI_NON_VECTOR && CONFIG_CSI_NON_VECTOR == 1U))
    CSI_VECTOR_IRQ_ENTER_SP_SWITCH();
#endif /* BSP_CONFIG_CHIP_GC9005 && SYSTEM_RTTHREAD */

    HAL_TIM_IRQHandler(htim);
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);

#if(defined BSP_CONFIG_CHIP_GC9005 && defined SYSTEM_RTTHREAD)
    /* leave interrupt */
    rt_interrupt_leave();
#elif(defined BSP_CONFIG_CHIP_GC9002 && !(defined CONFIG_CSI_NON_VECTOR && CONFIG_CSI_NON_VECTOR == 1U))
    CSI_VECTOR_IRQ_EXIT_SP_SWITCH();
#endif /* BSP_CONFIG_CHIP_GC9005 && SYSTEM_RTTHREAD */
}

int test_bsp_tim(int argc, char *argv[])
{
    htim = BSP_get_tim0_handle();
#if(defined BSP_CONFIG_CHIP_GC9005 && defined SYSTEM_RTTHREAD)
    ECLIC_Register_IRQ(TIM0_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 1, TEST_TIMx_IRQHandler);
#elif(defined BSP_CONFIG_CHIP_GC9002)
    csi_clic_register_irq(TIM0_IRQn, CLIC_VECTOR_INTERRUPT, CLIC_LEVEL_TRIGGER, 2, 1, TEST_TIMx_IRQHandler);
#endif /* SYSTEM_RTTHREAD */

    HAL_TIM_Base_Start_IT(htim);
    return 0;
}
#ifdef SYSTEM_RTTHREAD
MSH_CMD_EXPORT(test_bsp_tim, bsp config test tim);
#endif /* SYSTEM_RTTHREAD */

int test_bsp_pwm(int argc, char *argv[])
{
    htim = BSP_get_tim0_handle();

#ifdef BSP_CONFIG_TIM0_CH1_PWM_GEN_CH1
    HAL_TIM_PWM_Start(htim, TIM_CHANNEL_1);
#endif
#ifdef BSP_CONFIG_TIM0_CH2_PWM_GEN_CH2
    HAL_TIM_PWM_Start(htim, TIM_CHANNEL_2);
#endif
#ifdef BSP_CONFIG_TIM0_CH3_PWM_GEN_CH3
    HAL_TIM_PWM_Start(htim, TIM_CHANNEL_3);
#endif
#ifdef BSP_CONFIG_TIM0_CH4_PWM_GEN_CH4
    HAL_TIM_PWM_Start(htim, TIM_CHANNEL_4);
#endif
    return 0;
}
#ifdef SYSTEM_RTTHREAD
MSH_CMD_EXPORT(test_bsp_pwm, bsp config test pwm);
#endif /* SYSTEM_RTTHREAD */
#endif /* BSP_CONFIG_TIM0 */
