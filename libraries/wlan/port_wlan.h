/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2026-01-20     huyt       the first version
 */
#ifndef _PORT_WLAN_H_
#define _PORT_WLAN_H_


int port_wlan_get_ssid(char *ssid, uint16_t ssid_max_len);
int port_wlan_get_pswd(char *pswd, uint16_t pswd_max_len);



#endif /* _PORT_WLAN_H_ */
