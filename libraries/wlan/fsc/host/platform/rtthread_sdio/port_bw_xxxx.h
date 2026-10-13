/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-21     martin       the first version
 */
#ifndef _PORT_BW_XXXX_H_
#define _PORT_BW_XXXX_H_

#ifdef __cplusplus
extern "C" {
#endif

#ifdef RT_USING_WIFI
#include "wlan_dev.h"

rt_err_t fsc_bwxxxx_init(struct rt_wlan_device *wlan);
rt_err_t fsc_bwxxxx_set_mode(struct rt_wlan_device *wlan, rt_wlan_mode_t mode);
rt_err_t fsc_bwxxxx_scan(struct rt_wlan_device *wlan, struct rt_scan_info *scan_info);
rt_err_t fsc_bwxxxx_join(struct rt_wlan_device *wlan, struct rt_sta_info *sta_info);
rt_err_t fsc_bwxxxx_softap(struct rt_wlan_device *wlan, struct rt_ap_info *ap_info);
rt_err_t fsc_bwxxxx_disconnect(struct rt_wlan_device *wlan);
rt_err_t fsc_bwxxxx_ap_stop(struct rt_wlan_device *wlan);
rt_err_t fsc_bwxxxx_ap_deauth(struct rt_wlan_device *wlan, unsigned char mac[]);
rt_err_t fsc_bwxxxx_scan_stop(struct rt_wlan_device *wlan);
int      fsc_bwxxxx_get_rssi(struct rt_wlan_device *wlan);
rt_err_t fsc_bwxxxx_set_powersave(struct rt_wlan_device *wlan, int level);
int      fsc_bwxxxx_get_powersave(struct rt_wlan_device *wlan);
rt_err_t fsc_bwxxxx_cfg_promisc(struct rt_wlan_device *wlan, rt_bool_t start);
rt_err_t fsc_bwxxxx_cfg_filter(struct rt_wlan_device *wlan, struct rt_wlan_filter *filter);
rt_err_t fsc_bwxxxx_cfg_mgnt_filter(struct rt_wlan_device *wlan, rt_bool_t start);
rt_err_t fsc_bwxxxx_set_channel(struct rt_wlan_device *wlan, int channel);
int      fsc_bwxxxx_get_channel(struct rt_wlan_device *wlan);
rt_err_t fsc_bwxxxx_set_country(struct rt_wlan_device *wlan, rt_country_code_t country_code);
rt_country_code_t fsc_bwxxxx_get_country(struct rt_wlan_device *wlan);
rt_err_t fsc_bwxxxx_set_mac(struct rt_wlan_device *wlan, rt_uint8_t mac[]);
rt_err_t fsc_bwxxxx_get_mac(struct rt_wlan_device *wlan, rt_uint8_t mac[]);
int      fsc_bwxxxx_recv(struct rt_wlan_device *wlan, void *buff, int len);
int      fsc_bwxxxx_send(struct rt_wlan_device *wlan, void *buff, int len);
int      fsc_bwxxxx_send_raw_frame(struct rt_wlan_device *wlan, void *buff, int len);
int      fsc_bwxxxx_get_fast_info(void *data);
rt_err_t fsc_bwxxxx_fast_connect(void *data, rt_int32_t len);
void *sys_netif_register(void *dev, char *name);

#endif

#ifdef __cplusplus
}
#endif
#endif /* _PORT_BW_XXXX_H_ */
