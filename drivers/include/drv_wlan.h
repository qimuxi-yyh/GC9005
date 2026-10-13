/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2023-12-16     huyt       the first version
 */
#ifndef __DRV_WLAN_H__
#define __DRV_WLAN_H__

#ifdef __cplusplus
 extern "C" {
#endif

#include "drv_common.h"
#ifdef LIB_WLAN_USING_HUGEIC
#include <port_txw9xx.h>
#endif
#ifdef LIB_WLAN_USING_AIC8800M40
#include <port_aic8800xxx.h>
#endif
#ifdef LIB_WLAN_USING_AIC8800D40L
#include <port_aic8800d40l.h>
#endif
#ifdef LIB_WLAN_USING_FEASYCOM
#include <port_bw_xxxx.h>
#endif


#if(defined DRV_WLAN_TYPE && DRV_WLAN_TYPE == DRV_WLAN_AT_CLIENT)
#include "at_device.h"
#define DRV_WLAN_NAME       "at_uart"
#elif(defined DRV_WLAN_TYPE && DRV_WLAN_TYPE == DRV_WLAN_SDIO)

#else
#endif

#ifdef __cplusplus
 }
#endif

#endif /* __DRV_WLAN_H__ */
