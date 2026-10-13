/*
 * Copyright (c) 2006-2020, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2020-04-15     huyt         first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include "gc90xx_hal.h"
#include "main.h"
#include <netdb.h>
#include <netdev.h>

#ifdef CONFIG_USER_SHARE_MEM_ENABLE
#include "port_sm.h"
#endif /* CONFIG_USER_SHARE_MEM_ENABLE */

#if(defined MIRACAST_TYPE_ERYANET)
#include "port_eryanet.h"
#elif(defined MIRACAST_TYPE_ECTINY || defined MIRACAST_TYPE_ECTINY_OVERSEAS)
#include "port_ECTiny.h"
#endif /* MIRACAST_TYPE_ERYANET */

#ifdef PKG_USING_CJSON
#include "cJSON.h"
#endif /* PKG_USING_CJSON */

#define DBG_TAG     "main"
#define DBG_LVL     DBG_LOG
#include <rtdbg.h>

#if(defined RT_USING_WIFI && defined LIB_WLAN_USING_AUTO_START)
static void wlan_init(void);
#endif /* RT_USING_WIFI && LIB_WLAN_USING_AUTO_START*/

int main(int argc, char *argv[])
{
#ifdef CONFIG_DDR_SIZE_VERIFY_ENABLE
    DDR_Size_Verify();
#endif

#ifdef CONFIG_USER_CUSTOMER_APP_ENABLE
    CustApp_vInitEnterance();
#endif

#ifdef CONFIG_USER_WDT_ENABLE
    WDG_CPU0_Init();
#endif

#ifdef CONFIG_USER_RTC_CALIBRATE_ENABLE
    HWTimer_10ms_Init();
#endif

#if(defined RT_USING_WIFI && defined LIB_WLAN_USING_AUTO_START)
    wlan_init();
#endif /* RT_USING_WIFI && LIB_WLAN_USING_AUTO_START*/

#ifdef CONFIG_USER_SHARE_MEM_ENABLE
    ShareMemoryHandshake();
#if(defined MIRACAST_TYPE_ERYANET)
    eryanet_server_start(0);
#elif(defined MIRACAST_TYPE_ECTINY || defined MIRACAST_TYPE_ECTINY_OVERSEAS)
    ECTiny_start();
#endif /* MIRACAST_TYPE_ERYANET */
#endif /* CONFIG_USER_SHARE_MEM_ENABLE */

    rt_thread_delete(rt_thread_self());

    return RT_EOK;
}

#if(defined RT_USING_WIFI && defined LIB_WLAN_USING_AUTO_START)
static void wlan_init(void)
{
    rt_thread_delay(500);
#if(defined CONFIG_WLAN_MODE_STA)
    rt_wlan_set_mode(RT_WLAN_DEVICE_STA_NAME, RT_WLAN_STATION);
#elif(defined CONFIG_WLAN_MODE_AP)
    rt_wlan_set_mode(RT_WLAN_DEVICE_STA_NAME, RT_WLAN_AP);
#endif

#ifdef LIB_WLAN_USING_AIC8800D40L
    extern int Cli_RunCmd(char *CmdBuffer);
#if(defined CONFIG_WLAN_MODE_AP)
    #ifdef CONFIG_WLAN_WORK_5G
    Cli_RunCmd("START_AP 5G");
    #else
    Cli_RunCmd("START_AP 2.4G");
    #endif /* CONFIG_WLAN_WORK_5G */
#elif(defined CONFIG_WLAN_MODE_P2P)
    #ifdef CONFIG_WLAN_WORK_5G
    Cli_RunCmd("START_P2P 5G");
    #else
    Cli_RunCmd("START_P2P 2.4G");
    #endif /* CONFIG_WLAN_WORK_5G */
#endif /* CONFIG_WLAN_MODE_AP */
#endif /* LIB_WLAN_USING_AIC8800D40L */
    // chenge netdev default
    struct netdev *dev = netdev_get_by_name("w0");
    if(dev) {
        netdev_set_default(dev);
    }
    rt_thread_delay(1000);
}
#endif /* RT_USING_WIFI && LIB_WLAN_USING_AUTO_START*/
/******************** end of file *******************/

