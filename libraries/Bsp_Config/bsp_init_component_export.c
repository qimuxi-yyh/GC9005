/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-28     huyt       the first version
 */
#include <gc90xx_hal.h>
#include <gc90xx_hal_conf.h>
#include <bsp_include.h>
#include <bsp_def.h>

int bsp_init_component_export(void)
{
#ifdef BSP_CONFIG_GPIO_PIN
    bsp_pin_config();
#endif /* BSP_CONFIG_GPIO_PIN */

#ifdef BSP_CONFIG_UART
    bsp_uart_config();
#endif /* BSP_CONFIG_UART */

#ifdef BSP_CONFIG_CAN
    bsp_can_config();
#endif /* BSP_CONFIG_CAN */

#ifdef BSP_CONFIG_CANFD
    bsp_canfd_config();
#endif /* BSP_CONFIG_CANFD */

#ifdef BSP_CONFIG_I2C
    bsp_i2c_config();
#endif /* BSP_CONFIG_I2C */

#ifdef BSP_CONFIG_SPI
    bsp_spi_config();
#endif /* BSP_CONFIG_SPI */

#ifdef BSP_CONFIG_RTC
    bsp_rtc_config();
#endif /* BSP_CONFIG_RTC */

#ifdef BSP_CONFIG_TIM
    bsp_tim_config();
#endif /* BSP_CONFIG_TIM */
	return 0;
}


#ifdef SYSTEM_RTTHREAD
INIT_COMPONENT_EXPORT(bsp_init_component_export);
#endif /* SYSTEM_RTTHREAD */
