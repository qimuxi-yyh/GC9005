/*
 * Copyright (c) 2006-2020, GraphichinaSX Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2022-12-21     mazy         first version
 */
#include "drv_usbh.h"
#if defined(CONFIG_RUN_BOOTLOADER)||defined(CONFIG_RUN_CPU1)
#include "cfg_ca.h"
#include "cfg_autogen_c1.h"
#endif
#define DBG_TAG     "drv.usbh"
#define DBG_LVL     DRV_USBH_DEBUG_LVL
#include <rtdbg.h>

struct rt_device usbh_dev;

volatile uint32_t g_USBMSDInsertFlag = 0U;
#if defined(USE_USB_2_0)
volatile uint32_t g_USBIsStatusFlag = 0U;
#else
volatile uint32_t g_USBIsEnterCnt = 0U;
#endif

static volatile rt_mutex_t gUSBMutex = RT_NULL;
#if defined(CONFIG_RUN_BOOTLOADER)||defined(CONFIG_RUN_CPU1)
static void Boot_USBInsertIO_IrqPro(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    uint32_t insert_check_pin = CFG_u32Cfg2Pin(CFG_Get_usb_ctrl_insert_check_pin());
    GPIO_TypeDef* insert_check_port = CFG_pCfg2Port(CFG_Get_usb_ctrl_insert_check_port());

    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Pin = insert_check_pin;
#if defined(USE_USB_2_0)
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT | GPIO_MODE_IT_RISING;
#else
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT | GPIO_MODE_IT_FALLING;
#endif

    uint32_t int_flag = HAL_GPIO_GetInterruptStatus(insert_check_port, insert_check_pin);
    if(int_flag > 0)
    {
        g_USBMSDInsertFlag = 1;
    }
    HAL_GPIO_ClearInterruptFlag(insert_check_port, insert_check_pin);

    HAL_GPIO_SetInterrupt(insert_check_port, &GPIO_InitStruct, DISABLE);
}

static void Boot_GPIOA_EXTI_IRQHandler(void)
{
    rt_interrupt_enter();
    Boot_USBInsertIO_IrqPro();
    rt_interrupt_leave();
}

static void Boot_GPIOB_EXTI_IRQHandler(void)
{
    rt_interrupt_enter();
    Boot_USBInsertIO_IrqPro();
    rt_interrupt_leave();
}

static void Boot_GPIOC_EXTI_IRQHandler(void)
{
    rt_interrupt_enter();
    Boot_USBInsertIO_IrqPro();
    rt_interrupt_leave();
}

static void Boot_GPIOD_EXTI_IRQHandler(void)
{
    rt_interrupt_enter();
    Boot_USBInsertIO_IrqPro();
    rt_interrupt_leave();
}

void MonitorMSD_DPSta(void)
{
    if(CFG_Get_usb_if_use_insert_check())
    {
        GPIO_InitTypeDef GPIO_InitStruct = {0};

        uint32_t insert_check_pin = CFG_u32Cfg2Pin(CFG_Get_usb_ctrl_insert_check_pin());
        GPIO_TypeDef* insert_check_port = CFG_pCfg2Port(CFG_Get_usb_ctrl_insert_check_port());

        HAL_GPIO_StructInit(&GPIO_InitStruct);
        GPIO_InitStruct.Pin = insert_check_pin;
#if defined(USE_USB_2_0)
        GPIO_InitStruct.Mode = GPIO_MODE_INPUT | GPIO_MODE_IT_RISING;
#else
        GPIO_InitStruct.Mode = GPIO_MODE_INPUT | GPIO_MODE_IT_FALLING;
#endif

        switch((uint32_t)insert_check_port)
        {
        case GPIOA_BASE:
            ECLIC_Register_IRQ(GPIOA_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 0, Boot_GPIOA_EXTI_IRQHandler);
            break;
        case GPIOB_BASE:
            ECLIC_Register_IRQ(GPIOB_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 0, Boot_GPIOB_EXTI_IRQHandler);
            break;
        case GPIOC_BASE:
            ECLIC_Register_IRQ(GPIOC_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 0, Boot_GPIOC_EXTI_IRQHandler);
            break;
        case GPIOD_BASE:
            ECLIC_Register_IRQ(GPIOD_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 0, Boot_GPIOD_EXTI_IRQHandler);
            break;
        default:
            break;
        }

        HAL_GPIO_Init(insert_check_port, &GPIO_InitStruct);
        HAL_GPIO_SetInterrupt(insert_check_port, &GPIO_InitStruct, ENABLE);
    }
}

int checkMSDDevice(void)
{
    uint32_t cnt = 0;

    if(CFG_Get_usb_if_use_insert_check())
    {
        const uint32_t maxCnt = 50;
        while(1)
        {
            rt_thread_mdelay(2);
            if(g_USBMSDInsertFlag || (++cnt >= maxCnt))
            {
                break;
            }
        }
        return (cnt < maxCnt);
    }
    else
    {
#if defined(USE_USB_2_0)
        const uint32_t maxCnt = 200;
        while((g_USBIsStatusFlag & (1 << 4)) == 0)
        {
            rt_thread_mdelay(5);
            if(++cnt >= maxCnt) break;
        }
        return (cnt < maxCnt);
#else
        const uint32_t maxCnt = 120;
        for(int i=0; i<maxCnt; i++)
        {
            rt_thread_mdelay(5);
            if(g_USBIsEnterCnt >= 3)
            {
                return 1;
            }
        }
        return 0;
#endif
    }
}
#endif
struct usbh_msc *msc_dev_probe(uint32_t timeOutCnt)
{
    struct usbh_msc *msc_class = NULL;
    char devName[9] = "/dev/sda";
    uint32_t count = 0;

    while(1)
    {
        msc_class = (struct usbh_msc *)usbh_find_class_instance(devName);
        if (msc_class != NULL)
        {
            return msc_class;
        }

        devName[7] += 1;
        if(devName[7] > 'z')  //registered msc device is /dev/sda.../dev/sdz
        {
            devName[7] = 'a';
            rt_thread_mdelay(10);
            count += 1;
        }

        if((timeOutCnt > 0) && (count >= timeOutCnt))
        {
            return NULL;
        }
    }
}
#if defined(CONFIG_RUN_BOOTLOADER)||defined(CONFIG_RUN_CPU1)
void usb_hc_low_level_init(void)
{
#if defined(HARDWARE_V1_1)
    GPIO_InitTypeDef GPIO_InitStruct;
    HAL_GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.Pin = GPIO_PIN_16;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_16, GPIO_PIN_SET);
#else
    if(CFG_Get_usb_if_use_enable())
    {
        GPIO_InitTypeDef GPIO_InitStruct;
        HAL_GPIO_StructInit(&GPIO_InitStruct);
        uint32_t VBUS_EN_Pin = CFG_u32Cfg2Pin(CFG_Get_usb_ctrl_enable_pin());
        GPIO_TypeDef* VBUS_EN_Port = CFG_pCfg2Port(CFG_Get_usb_ctrl_enable_port());
        GPIO_InitStruct.Pin = VBUS_EN_Pin;
        HAL_GPIO_Init(VBUS_EN_Port, &GPIO_InitStruct);
        HAL_GPIO_WritePin(VBUS_EN_Port, VBUS_EN_Pin, GPIO_PIN_SET);  //200PINS PC30   100PINS PB16
    }
#endif

#if defined(USE_USB_1_1)
    HAL_RCC_DisableUSB1();
    rt_thread_mdelay(10);
    ECLIC_Register_IRQ(USB_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 0, NULL);
    HAL_RCC_EnableUSB1();
    HAL_RCC_ResetUSB1();
#elif defined(USE_USB_2_0)
    ECLIC_Register_IRQ(MUSBHFSC_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 0, NULL);
//    uint32_t tmpReg=RCC->USB_CTRL;
//    RCC->USB_CTRL=(tmpReg & ~(1<<31))|(1<<15);
    HAL_RCC_EnableUSB2CLK();
    HAL_RCC_ResetUSB2();
#else
    #error please define USE_USB_1_1 or USE_USB_2_0
#endif
}
#else
void usb_hc_low_level_init(void)
{
    rt_err_t ret;
#ifdef BSP_USING_VBUS_EN_CTRL
    GPIO_TypeDef *port = NULL;
    uint32_t pin = 0;
    GPIO_InitTypeDef GPIO_InitStruct;

    HAL_GPIO_StructInit(&GPIO_InitStruct);
#ifdef BSP_USING_USB1_1
    // VBUS EN pin
    ret = get_pin_by_name(BSP_USB1_1_VBUS_EN_PIN, &port, &pin);
    RT_ASSERT(ret == RT_EOK);
    GPIO_InitStruct.Pin = pin;
    HAL_GPIO_Init(port, &GPIO_InitStruct);
    HAL_GPIO_WritePin(port, GPIO_InitStruct.Pin, GPIO_PIN_SET);
#endif /* BSP_USING_USB1_1 */
#ifdef BSP_USING_USB2_0
    // VBUS EN pin
    ret = get_pin_by_name(BSP_USB2_0_VBUS_EN_PIN, &port, &pin);
    RT_ASSERT(ret == RT_EOK);
    GPIO_InitStruct.Pin = pin;
    HAL_GPIO_Init(port, &GPIO_InitStruct);
    HAL_GPIO_WritePin(port, GPIO_InitStruct.Pin, GPIO_PIN_SET);
#endif /* BSP_USING_USB2_0 */
#endif /* BSP_USING_VBUS_EN_CTRL */

#ifdef BSP_USING_USB1_1
    ECLIC_Register_IRQ(USB_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 0, NULL);
    HAL_RCC_EnableUSB1CLK();
    HAL_RCC_ResetUSB1();
#endif
#ifdef BSP_USING_USB2_0
    ECLIC_Register_IRQ(MUSBHFSC_IRQn, ECLIC_NON_VECTOR_INTERRUPT, ECLIC_LEVEL_TRIGGER, 2, 0, NULL);
    HAL_RCC_EnableUSB2CLK();
    HAL_RCC_ResetUSB2();
#endif
}
#endif
static rt_err_t musb_init(rt_device_t dev)
{
    /* Create the mutex first so that it is always valid even when no USB device
       is present at boot. All USB access paths (read/write/CheckUSB_Insert)
       depend on this mutex; a NULL mutex causes a load access fault crash. */
    if (gUSBMutex == RT_NULL)
    {
        gUSBMutex = rt_mutex_create("usbmutex", RT_IPC_FLAG_PRIO);
        if (gUSBMutex == RT_NULL)
        {
            LOG_E("create usb mutex failed.");
            return -RT_ERROR;
        }
    }

    usbh_initialize(USB_BUS_ID, SXW_USB_BASE);

    struct usbh_msc *msc_class = msc_dev_probe(500);
    if (msc_class == NULL)
    {
        /* No USB storage device plugged in. This is NOT an init failure:
           the device may be inserted later, and CheckUSB_Insert() handles
           hot-plug. Returning an error here would leave the device
           un-initialized and break later mount/access paths. */
        LOG_W("do not find /dev/sd* device, will retry later");
    }

    return RT_EOK;
}

static rt_err_t musb_open(rt_device_t dev, rt_uint16_t oflag)
{
    LOG_D("musb open");
    return RT_EOK;
}

static rt_err_t musb_close(rt_device_t dev)
{
    LOG_D("musb close");
    return RT_EOK;
}

static rt_ssize_t musb_read(rt_device_t dev, rt_off_t pos, void *buffer, rt_size_t size)
{
    int ret = 0;
    uint32_t readCnt = 0;
    const uint32_t readCntMax = 5;

    if (gUSBMutex == RT_NULL)
    {
        LOG_E("usb mutex not created, read failed");
        return -1;
    }

    rt_mutex_take(gUSBMutex, RT_WAITING_FOREVER);

    struct usbh_msc *msc_class = msc_dev_probe(1);
    if (msc_class == NULL)
    {
        LOG_E("do not find /dev/sd* device");
        rt_mutex_release(gUSBMutex);
        return -1;
    }

    while(readCnt < readCntMax)  //由于会出现读写失败的情况，因此需要确保读取数据的正确性
    {
        ret = usbh_msc_scsi_read10(msc_class, pos, buffer, size);
        if (ret < 0)
        {
            LOG_E("scsi_read10 error, ret:%d", ret);
            readCnt++;
        }
        else
        {
            break;
        }
    }

    rt_mutex_release(gUSBMutex);

    if(ret < 0)
    {
        return ret;
    }

    return size;
}

static rt_ssize_t musb_write(rt_device_t dev, rt_off_t pos, const void *buffer, rt_size_t size)
{
    int ret = 0;
    uint32_t writeCnt = 0;
    const uint32_t writeCntMax = 5;

    if (gUSBMutex == RT_NULL)
    {
        LOG_E("usb mutex not created, write failed");
        return -1;
    }

    rt_mutex_take(gUSBMutex, RT_WAITING_FOREVER);

    struct usbh_msc *msc_class = msc_dev_probe(1);
    if (msc_class == NULL)
    {
        LOG_E("do not find /dev/sd* device");
        rt_mutex_release(gUSBMutex);
        return -1;
    }

    while(writeCnt < writeCntMax)  //由于会出现读写失败的情况，因此需要确保写入数据的正确性
    {
        ret = usbh_msc_scsi_write10(msc_class, pos, buffer, size);
        if (ret < 0)
        {
            LOG_E("scsi_write10 error, ret:%d", ret);
            writeCnt++;
        }
        else
        {
            break;
        }
    }

    rt_mutex_release(gUSBMutex);

    if(ret < 0)
    {
        return ret;
    }

    return size;
}

static rt_err_t musb_control(rt_device_t dev, int cmd, void *args)
{
    struct rt_device_blk_geometry *pt = (struct rt_device_blk_geometry *)args;
    if(NULL == pt)
    {
        return RT_EOK;
    }

    struct usbh_msc *msc_class = msc_dev_probe(1);
    if (msc_class == NULL)
    {
        LOG_E("do not find /dev/sda");
        return -1;
    }

    pt->block_size = msc_class->blocksize;
    pt->bytes_per_sector = msc_class->blocksize;
    pt->sector_count = msc_class->blocknum;

    return RT_EOK;
}


//1 插入状态  0 拔出状态
int CheckUSB_Insert(void)
{
#ifdef RT_USING_USB_HOST
    if (gUSBMutex == RT_NULL)
    {
        return 0;   /* mutex not created, treat as no device inserted */
    }

    rt_mutex_take(gUSBMutex, RT_WAITING_FOREVER);

    struct usbh_msc *msc_class = msc_dev_probe(1);
    if (msc_class == NULL)
    {
        LOG_E("do not find /dev/sd* device");
        rt_mutex_release(gUSBMutex);
        return 0;
    }

    int ret = check_msc_connect_status(msc_class);
    if(ret >= 0)
    {
        rt_mutex_release(gUSBMutex);
        return 1;
    }

    usbh_deinitialize(USB_BUS_ID);
    usbh_initialize(USB_BUS_ID, SXW_USB_BASE);

    do
    {
        msc_class = msc_dev_probe(1);
    } while(msc_class != NULL);

    rt_mutex_release(gUSBMutex);
#endif
    return 0;
}

int musb_usbh_register(void)
{
    rt_err_t res = -RT_ERROR;

    usbh_dev.type    = RT_Device_Class_USBHost;
    usbh_dev.init    = musb_init;
    usbh_dev.open    = musb_open;
    usbh_dev.close   = musb_close;
    usbh_dev.read    = musb_read;
    usbh_dev.write   = musb_write;
    usbh_dev.control = musb_control;

    res = rt_device_register(&usbh_dev, USB_HOST_DEVICE, RT_DEVICE_FLAG_DEACTIVATE);
    if (res != RT_EOK)
    {
        LOG_E("register msc device failed res = %d", res);
        return -RT_ERROR;
    }

    return RT_EOK;
}
INIT_DEVICE_EXPORT(musb_usbh_register);

int musb_usbh_unregister(void)
{
    rt_err_t res = -RT_ERROR;

    res = rt_device_unregister(&usbh_dev);
    if (res != RT_EOK)
    {
        LOG_E("unregister msc device failed res = %d", res);
        return -RT_ERROR;
    }

    return RT_EOK;
}
#if !defined(CONFIG_RUN_BOOTLOADER)&&!defined(CONFIG_RUN_CPU1)
#include <dfs_fs.h>
static int mount_usb(int argc, char *argv[])
{
    struct usbh_msc *msc_class = NULL;
    rt_device_t usbh = rt_device_find(USB_HOST_DEVICE);
    if (usbh != RT_NULL && usbh->type == RT_Device_Class_USBHost)
    {
        rt_device_init(usbh);
    }
    msc_class = msc_dev_probe(0);
    if (msc_class != NULL)
    {
        if (dfs_mount(USB_HOST_DEVICE, "/", "elm", 0, 0) == 0)
        {
            LOG_I("Filesystem(usb) mount success!");
            return RT_EOK;
        } else {
            LOG_E("Failed to mount filesystem(usb)!");
        }
    } else {
        LOG_E("usb dev probe fail");
    }
    return -RT_ERROR;
}
MSH_CMD_EXPORT(mount_usb, mount the usb to filesystem);
#endif
