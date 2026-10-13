/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-10     huyt       the first version
 */
#ifndef _BSP_INCLUDE_H_
#define _BSP_INCLUDE_H_

#include <gc90xx_hal.h>


UART_HandleTypeDef *BSP_get_uart0_handle(void);
UART_HandleTypeDef *BSP_get_uart1_handle(void);
UART_HandleTypeDef *BSP_get_uart2_handle(void);
UART_HandleTypeDef *BSP_get_uart3_handle(void);
UART_HandleTypeDef *BSP_get_uart4_handle(void);
UART_HandleTypeDef *BSP_get_uart5_handle(void);

#if(defined BSP_CONFIG_CHIP_GC9005)
CAN_HandleTypeDef *BSP_get_can0_handle(void);
CAN_HandleTypeDef *BSP_get_can1_handle(void);
#endif

CANFD_HandleTypeDef *BSP_get_canfd0_handle(void);
CANFD_HandleTypeDef *BSP_get_canfd1_handle(void);

SPI_HandleTypeDef *BSP_get_spi0_handle(void);
SPI_HandleTypeDef *BSP_get_spi1_handle(void);
SPI_HandleTypeDef *BSP_get_spi2_handle(void);
SPI_HandleTypeDef *BSP_get_spi3_handle(void);

I2C_HandleTypeDef *BSP_get_i2c0_handle(void);
I2C_HandleTypeDef *BSP_get_i2c1_handle(void);
I2C_HandleTypeDef *BSP_get_i2c2_handle(void);
I2C_HandleTypeDef *BSP_get_i2c3_handle(void);

RTC_HandleTypeDef *BSP_get_rtc_handle(void);

TIM_HandleTypeDef *BSP_get_tim0_handle(void);


#ifdef BSP_CONFIG_GPIO_PIN
int bsp_pin_config(void);
#endif /* BSP_CONFIG_GPIO_PIN */

#ifdef BSP_CONFIG_UART
int bsp_uart_config(void);
#endif /* BSP_CONFIG_UART */

#ifdef BSP_CONFIG_CAN
int bsp_can_config(void);
#endif /* BSP_CONFIG_CAN */

#ifdef BSP_CONFIG_CANFD
int bsp_canfd_config(void);
#endif /* BSP_CONFIG_CANFD */

#ifdef BSP_CONFIG_I2C
int bsp_i2c_config(void);
#endif /* BSP_CONFIG_I2C */

#ifdef BSP_CONFIG_SPI
int bsp_spi_config(void);
#endif /* BSP_CONFIG_SPI */

#ifdef BSP_CONFIG_RTC
int bsp_rtc_config(void);
#endif /* BSP_CONFIG_RTC */

#ifdef BSP_CONFIG_TIM
int bsp_tim_config(void);
#endif /* BSP_CONFIG_TIM */





#endif /* _BSP_INCLUDE_H_ */
