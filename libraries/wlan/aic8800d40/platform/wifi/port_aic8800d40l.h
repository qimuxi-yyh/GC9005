/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-13     huyt       the first version
 */
#ifndef _PORT_AIC8800D40L_H_
#define _PORT_AIC8800D40L_H_

#ifdef __cplusplus
extern "C" {
#endif

#ifdef RT_USING_WIFI

rt_err_t aic8800_init(struct rt_wlan_device *wlan);
rt_err_t aic8800_set_mode(struct rt_wlan_device *wlan, rt_wlan_mode_t mode);
rt_err_t aic8800_scan(struct rt_wlan_device *wlan, struct rt_scan_info *scan_info);
rt_err_t aic8800_join(struct rt_wlan_device *wlan, struct rt_sta_info *sta_info);
rt_err_t aic8800_softap(struct rt_wlan_device *wlan, struct rt_ap_info *ap_info);
rt_err_t aic8800_disconnect(struct rt_wlan_device *wlan);
rt_err_t aic8800_ap_stop(struct rt_wlan_device *wlan);
rt_err_t aic8800_ap_deauth(struct rt_wlan_device *wlan, unsigned char mac[]);
rt_err_t aic8800_scan_stop(struct rt_wlan_device *wlan);
int aic8800_get_rssi(struct rt_wlan_device *wlan);
rt_err_t aic8800_set_channel(struct rt_wlan_device *wlan, int channel);
int aic8800_get_channel(struct rt_wlan_device *wlan);
rt_err_t aic8800_set_country(struct rt_wlan_device *wlan, rt_country_code_t country_code);
rt_country_code_t aic8800_get_country(struct rt_wlan_device *wlan);
rt_err_t aic8800_set_mac(struct rt_wlan_device *wlan, rt_uint8_t *mac);
rt_err_t aic8800_get_mac(struct rt_wlan_device *wlan, rt_uint8_t *mac);
int aic8800_recv(struct rt_wlan_device *wlan, void *buff, int len);
int aic8800_send(struct rt_wlan_device *wlan, void *buff, int len);

#endif

#ifdef __cplusplus
}
#endif
#endif /* _PORT_AIC8800D40L_H_ */
