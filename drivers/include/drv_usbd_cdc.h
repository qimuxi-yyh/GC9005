/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-06-07     Administrator       the first version
 */
#ifndef GC9005LIB_DRIVERS_INCLUDE_DRV_USBD_CDC_H_
#define GC9005LIB_DRIVERS_INCLUDE_DRV_USBD_CDC_H_

#ifdef __cplusplus
 extern "C" {
#endif

#include "drv_common.h"
#include "usbh_core.h"
#include "usbh_msc.h"

#define USB_HOST_DEVICE "usbh"

 void usbd_cdc_init(void);
#ifdef __cplusplus
 }
#endif




#endif /* GC9005LIB_DRIVERS_INCLUDE_DRV_USBD_CDC_H_ */
