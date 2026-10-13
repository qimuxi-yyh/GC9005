/*
 * Copyright (c) 2006-2020, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2020-04-02     hqfang       first version
 *
 */

#include <rtthread.h>
#include <rtdevice.h>
#include "board.h"
#include "cpuport.h"
#include "drv_common.h"
#if defined(CONFIG_RUN_BOOTLOADER) || defined(CONFIG_RUN_CPU1)
#include "gc90x_display.h"
#include "inno_dphy/inno_dphy.h"
#endif

/** _end symbol defined in linker script of Nuclei SDK */
extern void *_end;

/** _heap_end symbol defined in linker script of Nuclei SDK */
extern void *_heap_end;
#define HEAP_BEGIN  &_end
#define HEAP_END    &_heap_end

/*
 * - Implemented and defined in Nuclei SDK system_<Device>.c file
 * - Required macro NUCLEI_BANNER set to 0
 */
extern void _init(void);
#ifdef RT_USING_SLAB
extern rt_uint32_t slab_info[12];
#endif
/**
 * @brief Setup hardware board for rt-thread
 *
 */
void rt_hw_board_init(void)
{
    /* OS Tick Configuration */
    rt_hw_ticksetup();

#ifdef RT_USING_HEAP
    rt_system_heap_init((void *) HEAP_BEGIN, (void *) HEAP_END);
#endif

    //_init(); // __libc_init_array is not used in RT-Thread

#ifdef HAL_SHAREDRAM_MODULE_ENABLED
    HAL_SharedRAM_Init();
#endif
#if  !defined(CONFIG_RUN_BOOTLOADER)&&!defined(CONFIG_RUN_CPU1)
    extern int rt_hw_dma_init(void);
    rt_hw_dma_init();
#endif
    /* USART driver initialization is open by default */
#ifdef RT_USING_SERIAL
    extern int rt_hw_uart_init(void);
    rt_hw_uart_init();
#endif

    /* Set the shell console output device */
#ifdef RT_USING_CONSOLE
    rt_console_set_device(RT_CONSOLE_DEVICE_NAME);
#endif
#if  !defined(CONFIG_RUN_BOOTLOADER)&&!defined(CONFIG_RUN_CPU1)
#ifdef RT_USING_SLAB
#ifndef RT_USING_PART_LOG_PRINT_DISABLE
    rt_kprintf("\nReset status:0x%08X\n", HAL_PMU_GetResetStatus());
    HAL_PMU_ClearResetStatus();
    rt_kprintf("\nslab info:\n");
    rt_kprintf("heap[0x%08X - 0x%08X], size 0x%X, 0x%X pages\n", slab_info[0], slab_info[1], slab_info[2], slab_info[3]);
    rt_kprintf("zone size 0x%X, zone page count 0x%X\n", slab_info[4], slab_info[5]);
    rt_kprintf("slab->memusage 0x%X, size 0x%X\n\n", slab_info[6], slab_info[7]);
#endif
#endif

#ifdef BSP_PRINT_CHIP_UUID_ENABLE
    const char *uuid = HAL_EFuse_ReadUUID24();
    uint8_t uuid_len= (uint8_t)rt_strlen(uuid);

    rt_kprintf("\nUUID20:");
    for(int i = 0; i < uuid_len; i++)
    {
        if((i % 4) == 0 && i != 0)
        {
            rt_kprintf("-");
        }
        rt_kprintf("%c", uuid[i]);
    }
    rt_kprintf("\nUUID32:");
    uuid = HAL_EFuse_ReadUUID32();
    for(int i = 0; i < 32; i++)
    {
        if((i % 4) == 0 && i != 0)
        {
            rt_kprintf("-");
        }
        rt_kprintf("%c", uuid[i]);
    }
    rt_kprintf("\n\n");
#endif /* BSP_PRINT_CHIP_UUID_ENABLE */
#endif
    /* Board underlying hardware initialization */
#ifdef RT_USING_COMPONENTS_INIT
    rt_components_board_init();
#endif
}


#ifdef RT_USING_FINSH
#include <finsh.h>
static void reboot(uint8_t argc, char **argv)
{
    HAL_RCC_SystemReset();
}
FINSH_FUNCTION_EXPORT_ALIAS(reboot, __cmd_reboot, Reboot System);
#endif /* RT_USING_FINSH */
#if  !defined(CONFIG_RUN_BOOTLOADER)&&!defined(CONFIG_RUN_CPU1)
__attribute__((optimize(0))) void rt_hw_us_delay(rt_uint32_t us)
{
    uint32_t count = HAL_RCC_GetSYSCLK()/1000000;
    count = count * us;
    for (uint32_t i = 0; i < count; ++i) {
        __NOP();
    }
}
void rt_hw_cpu_reset(void)
{
    HAL_RCC_SystemReset();
}
const char *rt_hw_cpu_arch(void)
{
    return "RISCV32";
}
#endif
uint32_t HAL_GetTick(void)
{
#ifdef SYSTEM_RTTHREAD
    return rt_tick_get();
#else
    uint64_t tick = SysTimer_GetHartCompareValue(0);
    return (tick%0xFFFFFFFF);
#endif
}
#if  !defined(CONFIG_RUN_BOOTLOADER)&&!defined(CONFIG_RUN_CPU1)
#ifdef BSP_USING_ETH

void phy_reset(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Pin = GPIO_PIN_17;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
    rt_thread_mdelay(20);
    HAL_GPIO_WritePin(GPIOB, GPIO_InitStruct.Pin, GPIO_PIN_SET);

    rt_thread_mdelay(30);
}

/**
* @brief ETH MSP Initialization
* This function configures the hardware resources used in this example
* @param heth: ETH handle pointer
* @retval None
*/
void HAL_ETH_MspInit(ETH_HandleTypeDef* heth)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(heth->Instance==ETH)
  {
    /**ETH GPIO Configuration
    PB1     ------> ETH_TXD0
    PB2     ------> ETH_TXD1
    PB3     ------> ETH_TXD2
    PB4     ------> ETH_TXD3
    PB5     ------> ETH_TX_ER
    PB6     ------> ETH_TX_EN
    PB7     ------> ETH_MDC
    PB8     ------> ETH_MDIO
    PB9     ------> ETH_RX_CLK
    PB10    ------> ETH_RXD0
    PB11    ------> ETH_RXD1
    PB12    ------> ETH_RXD2
    PB13    ------> ETH_RXD3
    PB14    ------> ETH_RXER
    PB15    ------> ETH_RX_DV
    PB22    ------> ETH_REF_CLK
    */
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Alternate = GPIO_AF6;
    GPIO_InitStruct.Pin = 0xBFDF;  //PB0-PB15
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_22;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
  }

}

/**
* @brief ETH MSP De-Initialization
* This function freeze the hardware resources used in this example
* @param heth: ETH handle pointer
* @retval None
*/
void HAL_ETH_MspDeInit(ETH_HandleTypeDef* heth)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(heth->Instance==ETH)
  {
    /**ETH GPIO Configuration
    /**ETH GPIO Configuration
    PB1     ------> ETH_TXD0
    PB2     ------> ETH_TXD1
    PB3     ------> ETH_TXD2
    PB4     ------> ETH_TXD3
    PB5     ------> ETH_TX_ER
    PB6     ------> ETH_TX_EN
    PB7     ------> ETH_MDC
    PB8     ------> ETH_MDIO
    PB9     ------> ETH_RX_CLK
    PB10    ------> ETH_RXD0
    PB11    ------> ETH_RXD1
    PB12    ------> ETH_RXD2
    PB13    ------> ETH_RXD3
    PB14    ------> ETH_RXER
    PB15    ------> ETH_RX_DV
    PB22    ------> ETH_REF_CLK
    */
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Alternate = GPIO_AF6;
    GPIO_InitStruct.Pin = 0xBFDF;  //PB0-PB15
    HAL_GPIO_DeInit(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_22;
    HAL_GPIO_DeInit(GPIOB, &GPIO_InitStruct);
  }
}

#endif /* BSP_USING_ETH */
#endif
/**
* @brief DISPLAY MSP De-Initialization
* This function freeze the hardware resources used in this example
* @param heth: DISPLAY handle pointer
* @retval None
*/
void HAL_VIDEOCAP_MspDeInit(VIDEOCAP_HandleTypeDef *hvideocap)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    if(hvideocap->Init.CaptureMode != VIDEOCAP_Mode_24BitRGB)
    {
        /**VIDEO GPIO Configuration
         * PC0      ------> VI_CK
         * PC1      ------> VI_D0
         * PC2      ------> VI_D1
         * PC3      ------> VI_D2
         * PC4      ------> VI_D3
         * PC5      ------> VI_D4
         * PC6      ------> VI_D5
         * PC7      ------> VI_D6
         * PC8      ------> VI_D7
         * PC17     ------> VI_VS
         * PC18     ------> VI_DE
         * */
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF0;
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5 |
                              GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_17 | GPIO_PIN_18;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
    }
    else
    {
        /**VIDEO GPIO Configuration
         * PC0      ------> VI_CK
         * PC1      ------> VI_D0
         * PC2      ------> VI_D1
         * PC3      ------> VI_D2
         * PC4      ------> VI_D3
         * PC5      ------> VI_D4
         * PC6      ------> VI_D5
         * PC7      ------> VI_D6
         * PC8      ------> VI_D7
         * PC9      ------> VI_D8
         * PC10     ------> VI_D9
         * PC11     ------> VI_D10
         * PC12     ------> VI_D11
         * PC13     ------> VI_D12
         * PC14     ------> VI_D13
         * PC15     ------> VI_D14
         * PC16     ------> VI_D15
         * PC17     ------> VI_VS
         * PC18     ------> VI_DE
         * PC19     ------> VI_HS
         * PC20     ------> VI_D16
         * PC21     ------> VI_D17
         * PC22     ------> VI_D18
         * PC23     ------> VI_D19
         * PC24     ------> VI_D20
         * PC25     ------> VI_D21
         * PC26     ------> VI_D22
         * PC27     ------> VI_D23
         * */
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF0;
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5 |
                              GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 |
                              GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15 | GPIO_PIN_16 | GPIO_PIN_17 |
                              GPIO_PIN_18 | GPIO_PIN_19 | GPIO_PIN_20 | GPIO_PIN_21 | GPIO_PIN_22 | GPIO_PIN_23 |
                              GPIO_PIN_24 | GPIO_PIN_25 | GPIO_PIN_26 | GPIO_PIN_27;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
    }
}

/**
  * @brief  VIDEOCAP MSP Init.
  * @param  hvideocap  Pointer to a UART_HandleTypeDef structure that contains
  *                the configuration information for the specified VIDEOCAP module.
  * @retval None
  */
void HAL_VIDEOCAP_MspInit(VIDEOCAP_HandleTypeDef *hvideocap)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    if(hvideocap->Init.CaptureMode != VIDEOCAP_Mode_24BitRGB)
    {
        /**VIDEO GPIO Configuration
         * PC0      ------> VI_CK
         * PC1      ------> VI_D0
         * PC2      ------> VI_D1
         * PC3      ------> VI_D2
         * PC4      ------> VI_D3
         * PC5      ------> VI_D4
         * PC6      ------> VI_D5
         * PC7      ------> VI_D6
         * PC8      ------> VI_D7
         * PC17     ------> VI_VS
         * PC18     ------> VI_DE
         * */
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5 |
                              GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_17 | GPIO_PIN_18;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
    }
    else
    {
        /**VIDEO GPIO Configuration
         * PC0      ------> VI_CK
         * PC1      ------> VI_D0
         * PC2      ------> VI_D1
         * PC3      ------> VI_D2
         * PC4      ------> VI_D3
         * PC5      ------> VI_D4
         * PC6      ------> VI_D5
         * PC7      ------> VI_D6
         * PC8      ------> VI_D7
         * PC9      ------> VI_D8
         * PC10     ------> VI_D9
         * PC11     ------> VI_D10
         * PC12     ------> VI_D11
         * PC13     ------> VI_D12
         * PC14     ------> VI_D13
         * PC15     ------> VI_D14
         * PC16     ------> VI_D15
         * PC17     ------> VI_VS
         * PC18     ------> VI_DE
         * PC19     ------> VI_HS
         * PC20     ------> VI_D16
         * PC21     ------> VI_D17
         * PC22     ------> VI_D18
         * PC23     ------> VI_D19
         * PC24     ------> VI_D20
         * PC25     ------> VI_D21
         * PC26     ------> VI_D22
         * PC27     ------> VI_D23
         * */
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5 |
                              GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 |
                              GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15 | GPIO_PIN_16 | GPIO_PIN_17 |
                              GPIO_PIN_18 | GPIO_PIN_19 | GPIO_PIN_20 | GPIO_PIN_21 | GPIO_PIN_22 | GPIO_PIN_23 |
                              GPIO_PIN_24 | GPIO_PIN_25 | GPIO_PIN_26 | GPIO_PIN_27;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
    }
}
/*以下程序为原架构程序，未引用*/
#if 1
#if defined(CONFIG_RUN_BOOTLOADER) || defined(CONFIG_RUN_CPU1)
void HAL_DPHY_MspInit(INNO_DPHY_InitTypedef* config)
{
    HAL_RCC_DispConfig(80, 3, 0, RCC_Disp_Pre_8, 1);//PLL 640MHz  LVDS
}
#endif
static void I2S_Freq_Config(I2S_HandleTypeDef *hi2s)
{
    // clock is set by rcc
    uint32_t byte_cycles = 0;
    /* configuration of prescaler */
    if(hi2s->Init.DataFormat == I2S_WSS_CLOCK_CYCLES_16)
    {
        byte_cycles = 16;
    }
    else if(hi2s->Init.DataFormat == I2S_WSS_CLOCK_CYCLES_24)
    {
        byte_cycles = 24;
    }
    else if(hi2s->Init.DataFormat == I2S_WSS_CLOCK_CYCLES_32)
    {
        byte_cycles = 32;
    }
    HAL_RCC_ConfigI2SCLK(hi2s->Init.AudioFreq, byte_cycles);
}

void HAL_I2S_MspInit(I2S_HandleTypeDef *hi2s)
{
#if 0
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    /* Peripheral clock enable */
    /**I2S GPIO Configuration
    PB28     ------> I2S_BCLK
    PB29     ------> I2S_WS
    PB30     ------> I2S_SDO
    */
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF5;
    GPIO_InitStruct.Pin = GPIO_PIN_28 | GPIO_PIN_29 | GPIO_PIN_30;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif
    I2S_Freq_Config(hi2s);
}

void HAL_CODEC_MspInit(I2S_HandleTypeDef *hi2s)
{
    //The 100 pin chip of GC9005 shares the same pin with PB30 and LINEOUT,
    //so PB30 must be initialized to input mode
#if defined(CHIP_100PINS)
    GPIO_InitTypeDef GPIO_InitStruct;
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pin = GPIO_PIN_30;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
#endif
}

void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    /* Peripheral clock enable */
    /**I2C GPIO Configuration
    PC4      ------> SCL0
    PC5      ------> SDA0
    PB18     ------> SCL1
    PB19     ------> SDA1
    */
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    if(hi2c->Instance == I2C0)
    {
        __HAL_RCC_I2C0_CLK_ENABLE();
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF3;
        GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5;
        HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
    }
    else if(hi2c->Instance == I2C1)
    {
        __HAL_RCC_I2C1_CLK_ENABLE();
        GPIO_InitStruct.Alternate = (uint32_t)GPIO_AF1;
        GPIO_InitStruct.Pin = GPIO_PIN_18 | GPIO_PIN_19;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    }
    else if(hi2c->Instance == I2C2)
    {
        __HAL_RCC_I2C2_CLK_ENABLE();
    }
    else if(hi2c->Instance == I2C3)
    {
        __HAL_RCC_I2C3_CLK_ENABLE();
    }
}

void HAL_DSI_MspInit(void)
{
    /** Init DDR clock & controller */
    __HAL_RCC_DDR_CLK_ENABLE();
    /** Init Display clock */
    HAL_RCC_DISPCLKConfig();
#if defined(CONFIG_RUN_BOOTLOADER) || defined(CONFIG_RUN_CPU1)
    HAL_RCC_SetDISPCLK(4, 1);
#else
    HAL_RCC_SetDISPCLK(4);
#endif
}

void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef *htim)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
}



#endif
/******************** end of file *******************/

