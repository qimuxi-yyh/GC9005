 /*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2023-12-15     huyt       the first version
 */
#include "drv_wlan.h"

#ifdef RT_USING_WIFI

#define LOG_TAG         "drv.wlan"
#define DBG_LVL         DRV_WLAN_DEBUG_LVL
#include <rtdbg.h>


#if(defined LIB_WLAN_USING_HUGEIC)
const struct rt_wlan_dev_ops wlan_ops = {
    .wlan_init            = hgic_txw9xx_init,
    .wlan_mode            = hgic_txw9xx_set_mode,
    .wlan_scan            = hgic_txw9xx_scan,
    .wlan_join            = hgic_txw9xx_join,
    .wlan_softap          = hgic_txw9xx_softap,
    .wlan_disconnect      = hgic_txw9xx_disconnect,
    .wlan_ap_stop         = hgic_txw9xx_ap_stop,
    .wlan_ap_deauth       = hgic_txw9xx_ap_deauth,
    .wlan_scan_stop       = hgic_txw9xx_scan_stop,
    .wlan_get_rssi        = hgic_txw9xx_get_rssi,
    .wlan_set_powersave   = hgic_txw9xx_set_powersave,
    .wlan_get_powersave   = hgic_txw9xx_get_powersave,
    .wlan_cfg_promisc     = hgic_txw9xx_cfg_promisc,
    .wlan_cfg_filter      = hgic_txw9xx_cfg_filter,
    .wlan_cfg_mgnt_filter = hgic_txw9xx_cfg_mgnt_filter,
    .wlan_set_channel     = hgic_txw9xx_set_channel,
    .wlan_get_channel     = hgic_txw9xx_get_channel,
    .wlan_set_country     = hgic_txw9xx_set_country,
    .wlan_get_country     = hgic_txw9xx_get_country,
    .wlan_set_mac         = hgic_txw9xx_set_mac,
    .wlan_get_mac         = hgic_txw9xx_get_mac,
    .wlan_recv            = hgic_txw9xx_recv,
    .wlan_send            = hgic_txw9xx_send,
    .wlan_send_raw_frame  = hgic_txw9xx_send_raw_frame,
    .wlan_get_fast_info   = hgic_txw9xx_get_fast_info,
    .wlan_fast_connect    = hgic_txw9xx_fast_connect,
};
#elif(defined LIB_WLAN_USING_AIC8800M40)
const struct rt_wlan_dev_ops wlan_ops = {
    .wlan_init            = aic_8800xxx_init,
    .wlan_mode            = aic_8800xxx_set_mode,
    .wlan_scan            = aic_8800xxx_scan,
    .wlan_join            = aic_8800xxx_join,
    .wlan_softap          = aic_8800xxx_softap,
    .wlan_disconnect      = aic_8800xxx_disconnect,
    .wlan_ap_stop         = aic_8800xxx_ap_stop,
    .wlan_ap_deauth       = aic_8800xxx_ap_deauth,
    .wlan_scan_stop       = aic_8800xxx_scan_stop,
    .wlan_get_rssi        = aic_8800xxx_get_rssi,
    .wlan_set_powersave   = aic_8800xxx_set_powersave,
    .wlan_get_powersave   = aic_8800xxx_get_powersave,
    .wlan_cfg_promisc     = aic_8800xxx_cfg_promisc,
    .wlan_cfg_filter      = aic_8800xxx_cfg_filter,
    .wlan_cfg_mgnt_filter = aic_8800xxx_cfg_mgnt_filter,
    .wlan_set_channel     = aic_8800xxx_set_channel,
    .wlan_get_channel     = aic_8800xxx_get_channel,
    .wlan_set_country     = aic_8800xxx_set_country,
    .wlan_get_country     = aic_8800xxx_get_country,
    .wlan_set_mac         = aic_8800xxx_set_mac,
    .wlan_get_mac         = aic_8800xxx_get_mac,
    .wlan_recv            = aic_8800xxx_recv,
    .wlan_send            = aic_8800xxx_send,
    .wlan_send_raw_frame  = aic_8800xxx_send_raw_frame,
    .wlan_get_fast_info   = aic_8800xxx_get_fast_info,
    .wlan_fast_connect    = aic_8800xxx_fast_connect,
};
#elif(defined LIB_WLAN_USING_AIC8800D40L)
static const struct rt_wlan_dev_ops wlan_ops = {
    .wlan_init            = aic8800_init,
    .wlan_mode            = aic8800_set_mode,
    .wlan_scan            = aic8800_scan,
    .wlan_join            = aic8800_join,
    .wlan_softap          = aic8800_softap,
    .wlan_disconnect      = aic8800_disconnect,
    .wlan_ap_stop         = aic8800_ap_stop,
    .wlan_ap_deauth       = aic8800_ap_deauth,
    .wlan_scan_stop       = aic8800_scan_stop,
    .wlan_get_rssi        = aic8800_get_rssi,
    .wlan_set_channel     = aic8800_set_channel,
    .wlan_get_channel     = aic8800_get_channel,
    .wlan_set_country     = aic8800_set_country,
    .wlan_get_country     = aic8800_get_country,
    .wlan_set_mac         = aic8800_set_mac,
    .wlan_get_mac         = aic8800_get_mac,
    .wlan_recv            = aic8800_recv,
    .wlan_send            = aic8800_send,
};
#elif(defined LIB_WLAN_USING_FEASYCOM)
const struct rt_wlan_dev_ops wlan_ops = {
    .wlan_init            = fsc_bwxxxx_init,
    .wlan_mode            = fsc_bwxxxx_set_mode,
    .wlan_scan            = fsc_bwxxxx_scan,
    .wlan_join            = fsc_bwxxxx_join,
    .wlan_softap          = fsc_bwxxxx_softap,
    .wlan_disconnect      = fsc_bwxxxx_disconnect,
    .wlan_ap_stop         = fsc_bwxxxx_ap_stop,
    .wlan_ap_deauth       = fsc_bwxxxx_ap_deauth,
    .wlan_scan_stop       = fsc_bwxxxx_scan_stop,
    .wlan_get_rssi        = fsc_bwxxxx_get_rssi,
    .wlan_set_powersave   = fsc_bwxxxx_set_powersave,
    .wlan_get_powersave   = fsc_bwxxxx_get_powersave,
    .wlan_cfg_promisc     = fsc_bwxxxx_cfg_promisc,
    .wlan_cfg_filter      = fsc_bwxxxx_cfg_filter,
    .wlan_cfg_mgnt_filter = fsc_bwxxxx_cfg_mgnt_filter,
    .wlan_set_channel     = fsc_bwxxxx_set_channel,
    .wlan_get_channel     = fsc_bwxxxx_get_channel,
    .wlan_set_country     = fsc_bwxxxx_set_country,
    .wlan_get_country     = fsc_bwxxxx_get_country,
    .wlan_set_mac         = fsc_bwxxxx_set_mac,
    .wlan_get_mac         = fsc_bwxxxx_get_mac,
    .wlan_recv            = fsc_bwxxxx_recv,
    .wlan_send            = fsc_bwxxxx_send,
    .wlan_send_raw_frame  = fsc_bwxxxx_send_raw_frame,
    .wlan_get_fast_info   = fsc_bwxxxx_get_fast_info,
    .wlan_fast_connect    = fsc_bwxxxx_fast_connect,
};
#endif /* LIB_WLAN_USING_HUGEIC */

#if(defined LIB_WLAN_USING_HUGEIC || defined LIB_WLAN_USING_AIC8800M40 || defined LIB_WLAN_USING_AIC8800D40L || defined LIB_WLAN_USING_FEASYCOM)
static struct rt_wlan_device wlan_dev;

static int rt_dev_wlan_init(void)
{
#if(defined DRV_WLAN_TYPE && DRV_WLAN_TYPE == DRV_WLAN_SDIO_USB)
    wlan_dev.user_data = &wlan_dev;
    rt_wlan_dev_register(&wlan_dev, RT_WLAN_DEVICE_STA_NAME, &wlan_ops, 0, NULL);
#elif(defined DRV_WLAN_TYPE && DRV_WLAN_TYPE == DRV_WLAN_AT_CLIENT)
    struct at_device *at_client_dev = at_device_get_by_name(AT_DEVICE_NAMETYPE_CLIENT, DRV_WLAN_AT_DEIVCE_NAME);
    at_client_dev->user_data2 = &wlan_dev;
    rt_wlan_dev_register(&wlan_dev, DRV_WLAN_NAME, &wlan_ops, RT_WLAN_FLAG_STA_ONLY, at_client_dev);
#endif /* DRV_WLAN_TYPE */
    return 0;
}
INIT_COMPONENT_EXPORT(rt_dev_wlan_init);
#endif /* LIB_WLAN_USING_HUGEIC || LIB_WLAN_USING_AIC8800M40 || LIB_WLAN_USING_AIC8800D40L || LIB_WLAN_USING_FEASYCOM */
#endif /* RT_USING_WIFI */
