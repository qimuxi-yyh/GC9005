/*
 * Copyright (c) 2006-2018, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2022-12-30     mazy         first version
 */
#ifndef __DRV_USBH_H_
#define __DRV_USBH_H_

#ifdef __cplusplus
 extern "C" {
#endif

#include "drv_common.h"
#include "usbh_core.h"
#include "usbh_msc.h"

#define USB_HOST_DEVICE "usbh"

void MonitorMSD_DPSta(void);
struct usbh_msc *msc_dev_probe(uint32_t timeOutCnt);

#ifdef __cplusplus
 }
#endif

#endif /* __DRV_USBH_H_ */
