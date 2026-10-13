/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-01-20     huyt       the first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include "gc90xx_hal.h"
#include <netdb.h>
#include <netdev.h>

int port_wlan_get_ssid(char *ssid, uint16_t ssid_max_len)
{
    int ssid_len = -1;
    const char *uuid = HAL_EFuse_ReadUUID24();
#if(defined LIB_WLAN_USING_AUTO_START && (defined CONFIG_WLAN_MODE_AP || CONFIG_WLAN_MODE_P2P))
#ifdef CONFIG_WLAN_SSID_AUTO
    #if(defined LIB_WLAN_USING_HUGEIC)
        ssid_len = rt_strlen("TXW-AP");
        strncpy(ssid, "TXW-AP", ssid_max_len);
        rt_memcpy(&ssid[ssid_len], &uuid[8], 8);
        ssid_len += 8;
    #elif(defined LIB_WLAN_USING_AIC8800D40L)
        #ifdef CONFIG_WLAN_MODE_AP
        ssid_len = rt_strlen("AIC-AP");
        strncpy(ssid, "AIC-AP", ssid_max_len);
        #else
        ssid_len = rt_strlen("AIC-DIRECT");
        strncpy(ssid, "AIC-DIRECT", ssid_max_len);
        #endif
        rt_memcpy(&ssid[ssid_len], &uuid[8], 8);
        ssid_len += 8;
    #endif /* LIB_WLAN_USING_HUGEIC - LIB_WLAN_USING_AIC8800D40L */
#else
    strncpy(ssid, CONFIG_WLAN_SSID, ssid_max_len);
#endif /* CONFIG_WLAN_SSID_AUTO */
#endif /* LIB_WLAN_USING_AUTO_START */
    return ssid_len;
}

int port_wlan_get_pswd(char *pswd, uint16_t pswd_max_len)
{
    int pswd_len = -1;
#if(defined LIB_WLAN_USING_AUTO_START && (defined CONFIG_WLAN_MODE_AP || CONFIG_WLAN_MODE_P2P) && !(defined CONFIG_WLAN_SERCURITY_TYPE_NONE))
    pswd_len = rt_strlen(CONFIG_WLAN_PSWD);
    strncpy(pswd, CONFIG_WLAN_PSWD, pswd_max_len);
#endif
    return pswd_len;
}
