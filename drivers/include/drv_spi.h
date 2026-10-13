/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2018-11-5      SummerGift   first version
 */
#ifndef __DRV_SPI_H__
#define __DRV_SPI_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "drv_common.h"
#if  defined(CONFIG_RUN_BOOTLOADER)||defined(CONFIG_RUN_CPU1)
rt_err_t rt_hw_spi_device_attach(const char *bus_name, const char *device_name, GPIO_TypeDef* cs_gpiox, uint32_t cs_gpio_pin);


struct gc90xx_hw_spi_cs
{
    GPIO_TypeDef* GPIOx;
    uint32_t GPIO_Pin;
};

struct gc90xx_spi_config
{
    SPI_TypeDef *Instance;
    char *bus_name;
    IRQn_Type irq_type;
    struct dma_config *dma_rx, *dma_tx;
};

struct gc90xx_spi_device
{
    rt_uint32_t pin;
    char *bus_name;
    char *device_name;
};

#define SPI_USING_RX_DMA_FLAG   (1<<0)
#define SPI_USING_TX_DMA_FLAG   (1<<1)

/* gc90xx spi dirver class */
struct gc90xx_spi
{
    SPI_HandleTypeDef handle;
    struct gc90xx_spi_config *config;
    struct rt_spi_configuration *cfg;

    struct
    {
        DMA_HandleTypeDef handle_rx;
        DMA_HandleTypeDef handle_tx;
    } dma;

    rt_uint8_t spi_dma_flag;
    struct rt_spi_bus spi_bus;
};
#endif

#ifdef __cplusplus
}
#endif

#endif /*__DRV_SPI_H__ */
