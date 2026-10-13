/**
  ******************************************************************************
  * @file   wifi_cli.c
  * @author AIC software development team
  ******************************************************************************
*/
/**
 * @attention
 * Copyright (c) 2018-2024 AICSemi Ltd. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <rtthread.h>
#include "wifi_cli.h"
#include "osal_debug.h"
#include "osal_service.h"
#include <stdio.h>
#include <string.h>
#include "rwnx_msg_tx.h"
#include "aic_ota.h"

typedef struct _cmd_entry {
    char *command;
    void (*function)(int, char **);
} cmd_entry;

extern struct aic_sdio_dev *g_sdio_dev;
#define CLI_RWNX_HW     g_sdio_dev->rwnx_hw

static void cmd_help(int argc, char **argv);

static void cmd_exit(int argc, char **argv)
{
    DBG_APP_INF("delete wifi cli task\n");
    rtos_task_delete(NULL);
}

static void cmd_wlan_status_get(int argc, char **argv)
{
    int ret;
    struct fhcustmsg_wlan_status_cfm cfm;
    ret = rwnx_send_fhcustmsg_wlan_status_req(CLI_RWNX_HW, &cfm);
    if (ret) {
        DBG_APP_ERR("fhcustmsg_wlan_status_get fail: %d\n", ret);
        return;
    }
    if (cfm.status == WLAN_DISCONNECT) {
        DBG_APP_INF("wlan_status: disconnect\n");
    } else if (cfm.status == WLAN_CONNECTED) {
        DBG_APP_INF("wlan_status: connected\n");
        DBG_APP_INF("ssid: \'%s\' (%3d dBm)\n", cfm.ussid, cfm.rssi);
        DBG_APP_INF("ip: %d.%d.%d.%d,  gw: %d.%d.%d.%d,  mk: %d.%d.%d.%d\n",
            (cfm.ip >> 0) & 0xff, (cfm.ip >> 8) & 0xff, (cfm.ip >> 16) & 0xff, (cfm.ip >> 24) & 0xff,
            (cfm.gw >> 0) & 0xff, (cfm.gw >> 8) & 0xff, (cfm.gw >> 16) & 0xff, (cfm.gw >> 24) & 0xff,
            (cfm.mk >> 0) & 0xff, (cfm.mk >> 8) & 0xff, (cfm.mk >> 16) & 0xff, (cfm.mk >> 24) & 0xff);
        DBG_MACIF_INF("dns1: %d.%d.%d.%d,  dns2: %d.%d.%d.%d\n",
            (cfm.dns1 >> 0) & 0xff, (cfm.dns1 >> 8) & 0xff, (cfm.dns1 >> 16) & 0xff, (cfm.dns1 >> 24) & 0xff,
            (cfm.dns2 >> 0) & 0xff, (cfm.dns2 >> 8) & 0xff, (cfm.dns2 >> 16) & 0xff, (cfm.dns2 >> 24) & 0xff);
    } else {
        DBG_APP_ERR("wlan_status: invalid status\n");
    }
}

static void cmd_sta_connect(int argc, char **argv)
{
    int ret;
    char *ssid, *passwd = NULL;
    if ((argc < 2) || (argc > 3)) {
        DBG_APP_ERR("Usage: connect SSID <PASSWORD>\n");
        return;
    }
    ssid = argv[1];
    if (argc > 2) {
        passwd = argv[2];
        DBG_APP_INF("connect ssid=%s, passwd=%s\n", ssid, passwd);
    } else {
        DBG_APP_INF("connect ssid=%s\n", ssid);
    }
    ret = rwnx_send_fhcustmsg_connect_req(CLI_RWNX_HW, ssid, passwd);
    if (ret) {
        DBG_APP_ERR("fhcustmsg_connect_req fail: %d\n", ret);
        return;
    }
    DBG_APP_INF("connecting...\n");
}

static void cmd_wifi_scan(int argc, char **argv)
{
    int ret;

    ret = rwnx_send_fhcustmsg_scan_req(CLI_RWNX_HW);
    if (ret) {
        DBG_APP_ERR("fhcustmsg_scan_req fail: %d\n", ret);
        return;
    }
    DBG_APP_INF("scanning...\n");
}

static void cmd_sta_disconnect(int argc, char **argv)
{
    int ret;
    ret = rwnx_send_fhcustmsg_disconnect_req(CLI_RWNX_HW);
    if (ret) {
        DBG_APP_ERR("fhcustmsg_disconnect_req fail: %d\n", ret);
        return;
    }
    DBG_APP_INF("disconnecting...\n");
}

static void cmd_enter_sleep(int argc, char **argv)
{
    int ret;
    ret = rwnx_send_fhcustmsg_enter_sleep_req(CLI_RWNX_HW);
    if (ret) {
        DBG_APP_ERR("fhcustmsg_enter_sleep_req fail: %d\n", ret);
        return;
    }
    DBG_APP_INF("Enter sleep\n");
}

static void cmd_exit_sleep(int argc, char **argv)
{
    int ret;
    ret = rwnx_send_fhcustmsg_exit_sleep_req(CLI_RWNX_HW);
    if (ret) {
        DBG_APP_ERR("fhcustmsg_exit_sleep_req fail: %d\n", ret);
        return;
    }
    DBG_APP_INF("Exit sleep\n");
}

#define MAC_FMT "%02x:%02x:%02x:%02x:%02x:%02x"

static void cmd_sta_get_mac(int argc, char **argv)
{
    int ret;
    struct fhcustmsg_mac_addr_cfm cfm;
    ret = rwnx_send_fhcustmsg_get_mac_addr_req(CLI_RWNX_HW, &cfm);
    if (ret) {
        DBG_APP_ERR("fhcustmsg_get_mac_addr_req fail: %d\n", ret);
        return;
    }
    DBG_APP_INF("mac: "MAC_FMT"\n",
            cfm.mac_addr[0], cfm.mac_addr[1], cfm.mac_addr[2], cfm.mac_addr[3], cfm.mac_addr[4], cfm.mac_addr[5]);
}

static void cmd_sta_set_mac(int argc, char **argv)
{
    int ret;
	uint8_t mac_addr[6];

	if (argc != 2) {
		DBG_APP_ERR("Usage: setmac xx:xx:xx:xx:xx:xx\n");
		return;
	}

	ret = sscanf(argv[1], MAC_FMT, (int *)&mac_addr[0], (int *)&mac_addr[1], (int *)&mac_addr[2], \
                            (int *)&mac_addr[3], (int *)&mac_addr[4], (int *)&mac_addr[5]);
    if (6 != ret)
    {
        DBG_APP_ERR("mac argument error\n");
        return;
    }

    ret = rwnx_send_fhcustmsg_set_mac_addr_req(CLI_RWNX_HW, mac_addr);
    if (ret) {
        DBG_APP_ERR("fhcustmsg_set_mac_addr_req fail: %d\n", ret);
        return;
    }
    DBG_APP_INF("set mac "MAC_FMT" success\n", mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
}


#include "ota_test_bin.h"

static void cmd_wifi_ota(int argc, char **argv)
{
    int ret;
    ret = aic_host_ota(CLI_RWNX_HW, (uint8_t *)host_wb_bin, host_wb_bin_size);
    if (ret) {
        DBG_APP_ERR("host ota fail: %d\n", ret);
        return;
    }

    DBG_APP_INF("ota success\n");

    ret = rwnx_send_fhcustmsg_reset_req(CLI_RWNX_HW);
    if (ret) {
        DBG_APP_ERR("fhcustmsg_reset_req fail: %d\n", ret);
        return;
    }
    DBG_APP_INF("reseting wifi...\n");
}

static void cmd_wifi_get_fw_version(int argc, char **argv)
{
    int ret;
    struct fhcustmsg_get_fw_version_cfm cfm;

    ret = rwnx_send_fhcustmsg_get_fw_version_req(CLI_RWNX_HW, &cfm);
    if (ret) {
        DBG_APP_ERR("fhcustmsg_disconnect_req fail: %d\n", ret);
        return;
    }
    DBG_APP_INF("fw version [%s]\n", cfm.version);
}

static void cmd_wifi_reset(int argc, char **argv)
{
    int ret;
    ret = rwnx_send_fhcustmsg_reset_req(CLI_RWNX_HW);
    if (ret) {
        DBG_APP_ERR("fhcustmsg_reset_req fail: %d\n", ret);
        return;
    }
    DBG_APP_INF("reseting...\n");
}

#if CONFIG_WLAN
static void cmd_wifi_connect_bssid(int argc, char **argv)
{
    DBG_APP_INF("wifi_connect_bssid command not fully implemented\n");
    // TODO: Implement wifi_connect_bssid functionality
}

static void cmd_wifi_info(int argc, char **argv)
{
    DBG_APP_INF("wifi_info command not fully implemented\n");
    // TODO: Implement wifi_info functionality
}

static void cmd_wifi_on(int argc, char **argv)
{
    DBG_APP_INF("wifi_on command not fully implemented\n");
    // TODO: Implement wifi_on functionality
}

static void cmd_wifi_off(int argc, char **argv)
{
    DBG_APP_INF("wifi_off command not fully implemented\n");
    // TODO: Implement wifi_off functionality
}

static void cmd_wifi_ap(int argc, char **argv)
{
    DBG_APP_INF("wifi_ap command not fully implemented\n");
    // TODO: Implement wifi_ap functionality
}

static void cmd_wifi_reorder_scan(int argc, char **argv)
{
    DBG_APP_INF("wifi_reoder_scan command not fully implemented\n");
    // TODO: Implement wifi_reorder_scan functionality
}

#if SCAN_WITH_SSID
static void cmd_wifi_scan_with_ssid(int argc, char **argv)
{
    DBG_APP_INF("wifi_scan_with_ssid command not fully implemented\n");
    // TODO: Implement wifi_scan_with_ssid functionality
}

static void cmd_wifi_scan_with_multiple_ssid(int argc, char **argv)
{
    DBG_APP_INF("wifi_scan_with_multiple_ssid command not fully implemented\n");
    // TODO: Implement wifi_scan_with_multiple_ssid functionality
}
#endif

#if (CONFIG_INCLUDE_SIMPLE_CONFIG)
static void cmd_simple_config(int argc, char **argv)
{
    DBG_APP_INF("wifi_simple_config command not fully implemented\n");
    // TODO: Implement wifi_simple_config functionality
}
#endif

#if CONFIG_WPS
#if CONFIG_ENABLE_WPS
static void cmd_wps(int argc, char **argv)
{
    DBG_APP_INF("wifi_wps command not fully implemented\n");
    // TODO: Implement wifi_wps functionality
}
#endif

#if defined(CONFIG_ENABLE_WPS_AP) && CONFIG_ENABLE_WPS_AP
static void cmd_ap_wps(int argc, char **argv)
{
    DBG_APP_INF("wifi_ap_wps command not fully implemented\n");
    // TODO: Implement wifi_ap_wps functionality
}
#endif

#if CONFIG_ENABLE_P2P
static void cmd_wifi_p2p_start(int argc, char **argv)
{
    DBG_APP_INF("wifi_p2p_start command not fully implemented\n");
    // TODO: Implement wifi_p2p_start functionality
}

static void cmd_wifi_p2p_stop(int argc, char **argv)
{
    DBG_APP_INF("wifi_p2p_stop command not fully implemented\n");
    // TODO: Implement wifi_p2p_stop functionality
}

static void cmd_wifi_p2p_auto_go_start(int argc, char **argv)
{
    DBG_APP_INF("wifi_p2p_auto_go command not fully implemented\n");
    // TODO: Implement wifi_p2p_auto_go_start functionality
}

static void cmd_p2p_listen(int argc, char **argv)
{
    DBG_APP_INF("p2p_listen command not fully implemented\n");
    // TODO: Implement p2p_listen functionality
}

static void cmd_p2p_find(int argc, char **argv)
{
    DBG_APP_INF("p2p_find command not fully implemented\n");
    // TODO: Implement p2p_find functionality
}

static void cmd_p2p_peers(int argc, char **argv)
{
    DBG_APP_INF("p2p_peers command not fully implemented\n");
    // TODO: Implement p2p_peers functionality
}

static void cmd_p2p_info(int argc, char **argv)
{
    DBG_APP_INF("p2p_info command not fully implemented\n");
    // TODO: Implement p2p_info functionality
}

static void cmd_p2p_disconnect(int argc, char **argv)
{
    DBG_APP_INF("p2p_disconnect command not fully implemented\n");
    // TODO: Implement p2p_disconnect functionality
}

static void cmd_p2p_connect(int argc, char **argv)
{
    DBG_APP_INF("p2p_connect command not fully implemented\n");
    // TODO: Implement p2p_connect functionality
}
#endif
#endif

#if CONFIG_CONCURRENT_MODE
static void cmd_wifi_sta_and_ap(int argc, char **argv)
{
    DBG_APP_INF("wifi_sta_ap command not fully implemented\n");
    // TODO: Implement cmd_wifi_sta_and_ap functionality
}
#endif

static void cmd_debug(int argc, char **argv)
{
    DBG_APP_INF("wifi_debug command not fully implemented\n");
    // TODO: Implement wifi_debug functionality
}
#endif

#if CONFIG_SET_PRIORITY
static void cmd_set_priority(int argc, char **argv)
{
    DBG_APP_INF("set_pri command not fully implemented\n");
    // TODO: Implement set_priority functionality
}
#endif

#if CONFIG_CUSTOM_IE
static void cmd_add_ie(int argc, char **argv)
{
    DBG_APP_INF("add_ie command not fully implemented\n");
    // TODO: Implement add_ie functionality
}

static void cmd_update_ie(int argc, char **argv)
{
    DBG_APP_INF("update_ie command not fully implemented\n");
    // TODO: Implement update_ie functionality
}

static void cmd_del_ie(int argc, char **argv)
{
    DBG_APP_INF("del_ie command not fully implemented\n");
    // TODO: Implement del_ie functionality
}
#endif

static void cmd_http_request(int argc, char **argv)
{
    static char uri_get_wallpaper[256];
    int ret;

    if (argc != 2) {
        DBG_APP_ERR("Usage: http_request pagenum\n");
        return;
    }
    rt_snprintf(uri_get_wallpaper, sizeof(uri_get_wallpaper),
            "http://test.iwhopro.com"
                        "/howeartest/wifi/wallpaper/wallpaperMarket/selectWifiWallpaperPageByType?"
                        "bluetoothName=%s&projectCode=3859"
                        "&pageNum=%s&pageSize=1&styleId=5", "HK9%20Ultra%20Max", argv[1]);

    ret = rwnx_send_fhcustmsg_http_req(CLI_RWNX_HW, uri_get_wallpaper);
    if (ret) {
        DBG_APP_ERR("fhcustmsg_http_request_req fail: %d\n", ret);
        return;
    }
    DBG_APP_INF("http request...\n");
}

#if CONFIG_LWIP_LAYER
static void cmd_tcp(int argc, char **argv)
{
    DBG_APP_INF("tcp command not fully implemented\n");
    // TODO: Implement tcp functionality
}

static void cmd_udp(int argc, char **argv)
{
    DBG_APP_INF("udp command not fully implemented\n");
    // TODO: Implement udp functionality
}

static void cmd_ping(int argc, char **argv)
{
    if (argc != 2) {
        DBG_APP_ERR("Usage: ping <ip_address>\n");
        return;
    }
    DBG_APP_INF("ping command not fully implemented\n");
    // TODO: Implement ping functionality
}
#endif

#if CONFIG_SUSPEND
static void cmd_suspend(int argc, char **argv)
{
    DBG_APP_INF("wifi_suspend command not fully implemented\n");
    // TODO: Implement wifi_suspend functionality
}

static void cmd_resume(int argc, char **argv)
{
    DBG_APP_INF("wifi_resume command not fully implemented\n");
    // TODO: Implement wifi_resume functionality
}
#endif

static const cmd_entry wifi_cli_cmd_list[] = {
    {"status",  cmd_wlan_status_get},
    {"connect", cmd_sta_connect},
    {"scan", cmd_wifi_scan},
    {"disconnect", cmd_sta_disconnect},
    {"enter_sleep", cmd_enter_sleep},
    {"exit_sleep", cmd_exit_sleep},
    {"getmac", cmd_sta_get_mac},
    {"setmac", cmd_sta_set_mac},
    {"ota_test", cmd_wifi_ota},
    {"ver", cmd_wifi_get_fw_version},
    {"reset", cmd_wifi_reset},
    {"http_request", cmd_http_request},
#if CONFIG_WLAN
    {"wifi_connect_bssid", cmd_wifi_connect_bssid},
    {"wifi_info", cmd_wifi_info},
    {"wifi_on", cmd_wifi_on},
    {"wifi_off", cmd_wifi_off},
    {"wifi_ap", cmd_wifi_ap},
    {"wifi_reoder_scan", cmd_wifi_reorder_scan},
#if SCAN_WITH_SSID
    {"wifi_scan_with_ssid", cmd_wifi_scan_with_ssid},
    {"wifi_scan_with_multissid", cmd_wifi_scan_with_multiple_ssid},
#endif
    //{"iwpriv", cmd_wifi_iwpriv},
    //{"wifi_promisc", cmd_promisc},
#if (CONFIG_INCLUDE_SIMPLE_CONFIG)
    {"wifi_simple_config", cmd_simple_config},
#endif
#if CONFIG_WPS
#if CONFIG_ENABLE_WPS
    {"wifi_wps", cmd_wps},
#endif
#if defined(CONFIG_ENABLE_WPS_AP) && CONFIG_ENABLE_WPS_AP
    {"wifi_ap_wps", cmd_ap_wps},
#endif
#if CONFIG_ENABLE_P2P
    {"wifi_p2p_start", cmd_wifi_p2p_start},
    {"wifi_p2p_stop", cmd_wifi_p2p_stop},
    {"wifi_p2p_auto_go", cmd_wifi_p2p_auto_go_start},
    {"p2p_listen", cmd_p2p_listen},
    {"p2p_find", cmd_p2p_find},
    {"p2p_peers", cmd_p2p_peers},
    {"p2p_info", cmd_p2p_info},
    {"p2p_disconnect", cmd_p2p_disconnect},
    {"p2p_connect", cmd_p2p_connect},
#endif
#endif
#if CONFIG_CONCURRENT_MODE
    {"wifi_sta_ap",cmd_wifi_sta_and_ap},
#endif

    {"wifi_debug", cmd_debug},
#endif
#if CONFIG_LWIP_LAYER
    //{"app", cmd_app},
#if CONFIG_BSD_TCP
    {"tcp", cmd_tcp},
    {"udp", cmd_udp},
#endif
    {"ping", cmd_ping},
#endif
#if CONFIG_SUSPEND
    {"wifi_suspend",cmd_suspend},
    {"wifi_resume",cmd_resume},
#endif
#if 0  /*it does't work normal and is for specific needs*/ //CONFIG_CUSTOMER_EE_REQUEST
    {"wifi_stop_ap",cmd_stop_ap},
    {"wifi_resume_ap",cmd_resume_ap},
#endif
#if CONFIG_SET_PRIORITY
    {"set_pri", cmd_set_priority},
#endif
#if CONFIG_CUSTOM_IE
    {"add_ie", cmd_add_ie},
    {"update_ie", cmd_update_ie},
    {"del_ie", cmd_del_ie},
#endif
    {"exit", cmd_exit},
    {"help", cmd_help}
};

static void cmd_help(int argc, char **argv)
{
    int i;

    DBG_APP_INF("cmds:\n");

    for(i = 0; i < sizeof(wifi_cli_cmd_list) / sizeof(wifi_cli_cmd_list[0]); i++) {
        DBG_APP_INF("    %s", wifi_cli_cmd_list[i].command);
    }
    DBG_APP_INF("\n");
}

#define MAX_ARGC    10

static int parse_cmd(char *buf, char **argv)
{
    int argc = 0;

    rtos_memset(argv, 0, sizeof(argv)*MAX_ARGC);
    while ((argc < MAX_ARGC) && (*buf != '\0')) {
        argv[argc] = buf;
        argc ++;
        buf ++;

        while((*buf != ' ') && (*buf != '\0'))
            buf ++;

        while(*buf == ' ') {
            *buf = '\0';
            buf ++;
        }
        // Don't replace space
//        if(argc == 1){
//            if(strcmp(argv[0], "iwpriv") == 0){
//                if(*buf != '\0'){
//                    argv[1] = buf;
//                    argc ++;
//                }
//                break;
//            }
//        }
    }

    return argc;
}

char cmd_rx_buf[128];
rtos_semaphore wifi_cli_sema;

void wifi_cli_task(void *param)
{
    int i, argc, ret;
    char *cli_argv[MAX_ARGC];
    char temp_uart_buf[128];
    rtos_semaphore_create(&wifi_cli_sema, "cli_sema", 1, 0);
    DBG_APP_INF("start wifi_cli task\r\n");

    while (1){
        ret = rtos_semaphore_wait(wifi_cli_sema, -1);
        if (!ret) {
            rtos_memcpy(temp_uart_buf,cmd_rx_buf,100);
            if((argc = parse_cmd(temp_uart_buf, cli_argv)) > 0) {
                int found = 0;

                for(i = 0; i < sizeof(wifi_cli_cmd_list) / sizeof(wifi_cli_cmd_list[0]); i ++) {
                    if(strcmp((const char *)cli_argv[0], (const char *)(wifi_cli_cmd_list[i].command)) == 0) {
                        wifi_cli_cmd_list[i].function(argc, cli_argv);
                        found = 1;
                        break;
                    }
                }
                if(!found)
                    DBG_APP_ERR("unknown command '%s'", cli_argv[0]);
            }

            DBG_APP_INF("\r\n\n# ");
            cmd_rx_buf[0] = '\0';
            temp_uart_buf[0] = '\0';

        } else {
            DBG_APP_ERR("wifi cli sema wait err %d", ret);
        }
    }
}

int wifi_cli_init(void)
{
    rtos_task_handle task_handle;
    int ret;
    ret = rtos_task_create(wifi_cli_task, "wifi_cli_task", APP_WIFI_CLI_TASK,
                           app_wifi_cli_stack_size, NULL, app_wifi_cli_priority,
                           &task_handle);
    if (ret) {
        DBG_APP_ERR("wifi cli task create fail,%d\n", ret);
    }
    return ret;
}

int wifi_cli_handler(int argc, char** argv)
{
    int len = 0,cur_len = 0;
    rtos_memset(cmd_rx_buf,0,100);
    for(uint8_t i = 1; i < argc; i ++){
        cur_len = strlen(argv[i]);
        rtos_memcpy(&cmd_rx_buf[len], argv[i], cur_len);
        cmd_rx_buf[len + cur_len] = ' ';
        len += cur_len + 1;
    }
    ASSERT_ERR(len < sizeof(cmd_rx_buf));
    rtos_semaphore_signal(wifi_cli_sema, false);
    return 0;
}
