/*
 * Copyright (c) 2006-2020, GraphichinaSX Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2022-12-21     mazy         first version
 */
#include "drv_sdio.h"
#if defined(CONFIG_RUN_BOOTLOADER)||defined(CONFIG_RUN_CPU1)
#include "cfg_ca.h"
#include "cfg_autogen_c1.h"

#define DBG_TAG     "drv.sdioex"
#define DBG_LVL     DBG_INFO
#include <rtdbg.h>

static struct rt_device sdioex_dev;
static SDIO_TypeDef sd_instance = {.Host = SDIO_Host, .Slot = SDIO_Slot0 };
static SD_HandleTypeDef hsdHandle = {.Instance = &sd_instance };
static rt_sem_t sdioSem = RT_NULL;

#define BSP_SDIO0_WP_PIN_AFx    GPIO_AF6
#define BSP_SDIO0_CLK_PIN_AFx   GPIO_AF6
#define BSP_SDIO0_CMD_PIN_AFx   GPIO_AF6
#define BSP_SDIO0_D0_PIN_AFx    GPIO_AF6
#define BSP_SDIO0_D1_PIN_AFx    GPIO_AF6
#define BSP_SDIO0_D2_PIN_AFx    GPIO_AF6
#define BSP_SDIO0_D3_PIN_AFx    GPIO_AF6
#define BSP_SDIO0_CD_PIN_AFx    GPIO_AF6
#define BSP_SDIO0_WP_GPIO       GPIOB
#define BSP_SDIO0_WP_PIN        GPIO_PIN_25
#define BSP_SDIO0_CLK_GPIO      GPIOB
#define BSP_SDIO0_CLK_PIN       GPIO_PIN_25
#define BSP_SDIO0_CMD_GPIO      GPIOB
#define BSP_SDIO0_CMD_PIN       GPIO_PIN_26
#define BSP_SDIO0_D0_GPIO       GPIOB
#define BSP_SDIO0_D0_PIN        GPIO_PIN_27
#define BSP_SDIO0_D1_GPIO       GPIOB
#define BSP_SDIO0_D1_PIN        GPIO_PIN_28
#define BSP_SDIO0_D2_GPIO       GPIOB
#define BSP_SDIO0_D2_PIN        GPIO_PIN_29
#define BSP_SDIO0_D3_GPIO       GPIOB
#define BSP_SDIO0_D3_PIN        GPIO_PIN_30
#define BSP_SDIO0_CD_GPIO       GPIOB
#define BSP_SDIO0_CD_PIN        GPIO_PIN_31

/**
  * @brief SDIO MSP Initialization
  * This function configures the hardware resources used in this example
  * @param  SDIOx Pointer to SDMMC register base
  * @retval None
*/
void SDIO_MspInit(SDIO_TypeDef *SDIOx)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    /* Peripheral clock enable */
    __HAL_RCC_SDIO_CLK_ENABLE();
    if(SDIOx->Slot == SDIO_Slot0)
    {
        __HAL_RCC_SDIO0_DELAY_ENABLE();
        /**SDIO GPIO Configuration
        PB24     ------> SDIO0_WP
        PB25     ------> SDIO0_CLK
        PB26     ------> SDIO0_CMD
        PB27     ------> SDIO0_D0
        PB28     ------> SDIO0_D1
        PB29     ------> SDIO0_D2
        PB30     ------> SDIO0_D3
        PB31     ------> SDIO0_CD
        */
        GPIO_InitTypeDef GPIO_InitStruct;
        HAL_GPIO_StructInit(&GPIO_InitStruct);
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Pull = GPIO_PULLUP;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

        GPIO_InitStruct.Alternate = (uint32_t)BSP_SDIO0_WP_PIN_AFx;
        GPIO_InitStruct.Pin = BSP_SDIO0_WP_PIN;
        HAL_GPIO_Init(BSP_SDIO0_WP_GPIO, &GPIO_InitStruct);

        GPIO_InitStruct.Alternate = (uint32_t)BSP_SDIO0_CLK_PIN_AFx;
        GPIO_InitStruct.Pin = BSP_SDIO0_CLK_PIN;
        HAL_GPIO_Init(BSP_SDIO0_CLK_GPIO, &GPIO_InitStruct);

        GPIO_InitStruct.Alternate = (uint32_t)BSP_SDIO0_CMD_PIN_AFx;
        GPIO_InitStruct.Pin = BSP_SDIO0_CMD_PIN;
        HAL_GPIO_Init(BSP_SDIO0_CMD_GPIO, &GPIO_InitStruct);

        GPIO_InitStruct.Alternate = (uint32_t)BSP_SDIO0_D0_PIN_AFx;
        GPIO_InitStruct.Pin = BSP_SDIO0_D0_PIN;
        HAL_GPIO_Init(BSP_SDIO0_D0_GPIO, &GPIO_InitStruct);

        GPIO_InitStruct.Alternate = (uint32_t)BSP_SDIO0_D1_PIN_AFx;
        GPIO_InitStruct.Pin = BSP_SDIO0_D1_PIN;
        HAL_GPIO_Init(BSP_SDIO0_D1_GPIO, &GPIO_InitStruct);

        GPIO_InitStruct.Alternate = (uint32_t)BSP_SDIO0_D2_PIN_AFx;
        GPIO_InitStruct.Pin = BSP_SDIO0_D2_PIN;
        HAL_GPIO_Init(BSP_SDIO0_D2_GPIO, &GPIO_InitStruct);

        GPIO_InitStruct.Alternate = (uint32_t)BSP_SDIO0_D3_PIN_AFx;
        GPIO_InitStruct.Pin = BSP_SDIO0_D3_PIN;
        HAL_GPIO_Init(BSP_SDIO0_D3_GPIO, &GPIO_InitStruct);

        GPIO_InitStruct.Alternate = (uint32_t)BSP_SDIO0_CD_PIN_AFx;
        GPIO_InitStruct.Pin = BSP_SDIO0_CD_PIN;
        HAL_GPIO_Init(BSP_SDIO0_CD_GPIO, &GPIO_InitStruct);
    }
}

void HAL_SD_TxCpltCallback(SD_HandleTypeDef *hsd)
{
    rt_sem_release(sdioSem);
}

void HAL_SD_RxCpltCallback(SD_HandleTypeDef *hsd)
{
    rt_sem_release(sdioSem);
}

static void User_SDIO_IRQHandler(void)
{
    /* enter interrupt */
    rt_interrupt_enter();

    HAL_SD_IRQHandler(&hsdHandle);

    /* leave interrupt */
    rt_interrupt_leave();
}

static rt_err_t sdioex_init(rt_device_t dev)
{
    /* Enable sdio host clock. */
    *(uint32_t *)(0x41001044) = 0x30001;

    if(RT_NULL == sdioSem)
    {
        sdioSem = rt_sem_create("sdioSem", 0, RT_IPC_FLAG_PRIO);
        if (sdioSem == RT_NULL)
        {
            return RT_ERROR;
        }
    }

    return RT_EOK;
}

static rt_err_t sdioex_open(rt_device_t dev, rt_uint16_t oflag)
{
    uint8_t SD_state = HAL_OK;
    HAL_SD_CardStateTypeDef CardState = HAL_SD_CARD_READY;

    SDIO_HostInitTypeDef init;
    SDIO_Host_Struct_Init(&init);

    init.DebouncePeriod = 0x40;
    init.BurstLength = SDIO_Beats_8;
    init.CPRMClkEn = SDIO_DISABLE;
    init.CPRMEn = SDIO_DISABLE;

    SD_state = SDIO_HostReset(hsdHandle.Instance->Host);
    if(SD_state == HAL_OK)
    {
        SD_state = SDIO_HostInit(hsdHandle.Instance->Host, init);
        ECLIC_Register_IRQ(SDIO_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 1, User_SDIO_IRQHandler);
    }
    hsdHandle.Init.SpeedMode           = SDIO_Speed_Mode_Full;
    hsdHandle.Init.ClockMode           = SDIO_Clock_Mode_Programmable;
    hsdHandle.Init.BusWide             = SDIO_BUS_WIDE_1B;
    hsdHandle.Init.ClockDiv            = 0x1;

    if(SD_state == HAL_OK)
    {
        SD_state = HAL_SD_Init(&hsdHandle);
    }
    else
    {
        LOG_E("SD Host Init: FAIL.");
    }

    /* Configure SD Bus width */
    if(SD_state == HAL_OK)
    {
        /* Enable wide operation */
        if(HAL_SD_ConfigWideBusOperation(&hsdHandle, SDIO_BUS_WIDE_4B) != HAL_OK)
        {
            SD_state = HAL_ERROR;
        }
        else
        {
            SD_state = HAL_OK;
        }
    }

    if(SD_state == HAL_OK)
        return RT_EOK;
    else
        return RT_ERROR;
}

static rt_err_t sdioex_close(rt_device_t dev)
{
    HAL_SD_SetState(&hsdHandle, HAL_SD_STATE_RESET);

    return RT_EOK;
}

static rt_ssize_t sdioex_read(rt_device_t dev, rt_off_t pos, void *buffer, rt_size_t size)
{
    HAL_SD_StateTypeDef sta = HAL_SD_GetState(&hsdHandle);
    if(HAL_SD_STATE_ERROR == sta)
    {
        return 0;
    }

    uint32_t numOfBlock = size;
    uint8_t SD_state = HAL_SD_ReadBlocks_IT(&hsdHandle, (uint8_t *)buffer, pos, numOfBlock);
    if(SD_state != HAL_OK)
    {
        LOG_E("SD READ  : FAILED.");
        return 0;
    }

    rt_err_t result = rt_sem_take(sdioSem, RT_WAITING_FOREVER);
    if (result != RT_EOK)
    {
        LOG_E("take the sdio semaphore, failed.");
        return 0;
    }

//    uint8_t SD_state = HAL_SD_ReadBlocks(&hsdHandle, (uint8_t *)buffer, pos, numOfBlock, SDIO_CMDTIMEOUT);
//    if(SD_state != HAL_OK)
//    {
//        LOG_E("SD READ  : FAILED.");
//        return 0;
//    }

//    for(int i=0; i<size; i++)
//    {
//        uint8_t SD_state = HAL_SD_ReadBlocks(&hsdHandle, (uint8_t *)buffer, pos, 1, SDIO_CMDTIMEOUT);
//        if(SD_state != HAL_OK)
//        {
//            LOG_E("SD READ  : FAILED.");
//            return 0;
//        }
//
//        buffer += hsdHandle.SdCard.BlockSize;
//        pos++;
//    }

    return size;
}

static rt_ssize_t sdioex_write(rt_device_t dev, rt_off_t pos, const void *buffer, rt_size_t size)
{
    HAL_SD_StateTypeDef sta = HAL_SD_GetState(&hsdHandle);
    if(HAL_SD_STATE_ERROR == sta)
    {
        return 0;
    }

    uint32_t numOfBlock = size;
    uint8_t SD_state = HAL_SD_WriteBlocks_IT(&hsdHandle, (uint8_t *)buffer, pos, numOfBlock);
    if(SD_state != HAL_OK)
    {
        LOG_E("SD WRITE : FAILED.");
        return 0;
    }

    rt_err_t result = rt_sem_take(sdioSem, RT_WAITING_FOREVER);
    if (result != RT_EOK)
    {
        LOG_E("take the sdio semaphore, failed.");
        return 0;
    }

//    uint8_t SD_state = HAL_SD_WriteBlocks(&hsdHandle, (uint8_t *)buffer, pos, numOfBlock, SDIO_CMDTIMEOUT);
//    if(SD_state != HAL_OK)
//    {
//        LOG_E("SD WRITE : FAILED.");
//        return 0;
//    }

//    for(int i=0; i<size; i++)
//    {
//        uint8_t SD_state = HAL_SD_WriteBlocks(&hsdHandle, (uint8_t *)buffer, pos, 1, SDIO_CMDTIMEOUT);
//        if(SD_state != HAL_OK)
//        {
//            LOG_E("SD READ  : FAILED.");
//            return 0;
//        }
//
//        buffer += hsdHandle.SdCard.BlockSize;
//        pos++;
//    }

    return size;
}

static rt_err_t sdioex_control(rt_device_t dev, int cmd, void *args)
{
    if(RT_DEVICE_CTRL_BLK_GETGEOME == cmd)
    {
        struct rt_device_blk_geometry *pt = (struct rt_device_blk_geometry *)args;
        if(NULL == pt)
        {
            return RT_EOK;
        }

        pt->block_size = hsdHandle.SdCard.BlockSize;
        pt->bytes_per_sector = hsdHandle.SdCard.LogBlockSize;
        pt->sector_count = hsdHandle.SdCard.LogBlockNbr;
    }

    return RT_EOK;
}

//1 插入状态  0 拔出状态
int CheckSD_Insert(void)
{
    return ((hsdHandle.Instance->Slot->PSR & 0x10000) ? 1 : 0);
}

int sdioex_register(void)
{
    rt_err_t res = -RT_ERROR;

    sdioex_dev.type    = RT_Device_Class_SDIO;
    sdioex_dev.init    = sdioex_init;
    sdioex_dev.open    = sdioex_open;
    sdioex_dev.close   = sdioex_close;
    sdioex_dev.read    = sdioex_read;
    sdioex_dev.write   = sdioex_write;
    sdioex_dev.control = sdioex_control;

    res = rt_device_register(&sdioex_dev, "sdioex", RT_DEVICE_FLAG_DEACTIVATE);
    if (res != RT_EOK)
    {
        LOG_E("register sdioex device failed res = %d", res);
        return -RT_ERROR;
    }

    return RT_EOK;
}
INIT_DEVICE_EXPORT(sdioex_register);

int sdioex_register_unregister(void)
{
    rt_err_t res = -RT_ERROR;

    res = rt_device_unregister(&sdioex_dev);
    if (res != RT_EOK)
    {
        LOG_E("unregister sdioex device failed res = %d", res);
        return -RT_ERROR;
    }

    return RT_EOK;
}
#endif
