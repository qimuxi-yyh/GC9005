/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-05-19     huyt       the first version
 */

#include "../../hgic.h"
#include "os_porting.h"
#include <rtthread.h>
#include <string.h>
#include "utils/wpas_hapd.h"
#include <posix/stdlib.h>
#include "lwip/pbuf.h"
#include "defs.h"
#include "stdbool.h"
#include "port_wlan.h"

#ifdef PKG_USING_CJSON
#include "cJSON.h"
#endif /* PKG_USING_CJSON */

#include <sys/socket.h>
#include <netdb.h>
#include <netdev.h>

#ifndef MIRACAST_TYPE_ERYANET
void hgics_ble_att_read_cb(int hdl, int offset, char *data, int len)
{
    (void *)hdl;
    (void *)offset;
    (void *)data;
    (void *)len;
}
void hgics_ble_att_write_cb(int hdl, const char *data, int len)
{
    (void *)hdl;
    (void *)data;
    (void *)len;
}
#else
#ifndef MAC2STR
#define MAC2STR(a) (a)[0]&0xff, (a)[1]&0xff, (a)[2]&0xff, (a)[3]&0xff, (a)[4]&0xff, (a)[5]&0xff
#define MACSTR "%02x:%02x:%02x:%02x:%02x:%02x"
#define COMPACT_MACSTR "%02x%02x%02x%02x%02x%02x"
#endif

#define WLAN_DEV_NAME       RT_WLAN_DEVICE_STA_NAME
#define BLE_MODE_AP         5

#define BLE_MODE            BLE_MODE_AP
/*
{
    fun: “hotspot”,
    type: “0” // 0-成功，1-SSID 错误，2-密码错误，3-其他错误，4-连接中
}
*/
struct{
    char ip_data[16];
    char ssid_data[32];
    char pswd_data[32];
    uint32_t status : 3;
    uint32_t : 29;
}wlan_data;

static char read_data_srv_AAA5[512];

void hgics_ble_network_config_init(void)
{
    memset(wlan_data.ip_data, 0, sizeof(wlan_data.ip_data));
    memset(wlan_data.ssid_data, 0, sizeof(wlan_data.ssid_data));
    memset(wlan_data.pswd_data, 0, sizeof(wlan_data.pswd_data));
    strcpy(wlan_data.ip_data, "0.0.0.0");
    wlan_data.status = 0x0;
}

void hgics_ble_set_ip(const char *ip_str)
{
    hgic_dbg("set ip:%s\n", ip_str);
    rt_thread_mdelay(100);
    if(ip_str[0] != 0) {
        rt_strcpy(wlan_data.ip_data, ip_str);
    }
}

extern int sys_get_ndev_addr(char *mac);
extern int hgic_gatt_notify(uint16_t att_hdl, char *data, int len);
extern int hgic_gatt_indicate(uint16_t att_hdl, char *data, int len);


#define CHARACTER_VALUE_AAA1_HDL    3
#define CHARACTER_VALUE_AAA2_HDL    5
#define CHARACTER_VALUE_AAA3_HDL    7
#define CHARACTER_VALUE_AAA4_HDL    9
#define CHARACTER_VALUE_AAA5_HDL    11
#define CHARACTER_VALUE_AAA6_HDL    13
#define CHARACTER_VALUE_AAA7_HDL    15
#if 0
#define CHARACTER_VALUE_AAA8_HDL    17
#define CHARACTER_VALUE_AAA9_HDL    19
#define CHARACTER_VALUE_AAAA_HDL    21
#else
#define CHARACTER_VALUE_AAA9_HDL    17
#define CHARACTER_VALUE_AAAA_HDL    19
#define CHARACTER_VALUE_AAA8_HDL    21
#endif

static uint8_t android_task_flag = 0;
static uint8_t ios_task_flag = 0;
static void __android_task_exe(void);
static void __ios_task_exe(void);


/* GATT 服务 read callback len = 184, if read data size > 184 notice offset */
void hgics_ble_att_read_cb(int hdl, int offset, char *data, int len)
{
    if(offset > 0) return;
//    hgic_dbg("hdl:%d, offset:%d, len:%d\n", hdl, offset, len);
    switch (hdl) {
    case CHARACTER_VALUE_AAA1_HDL: {
        rt_strcpy(data, wlan_data.ip_data);
        hgic_dbg("ip:%s\n", wlan_data.ip_data);
    }break;
    case CHARACTER_VALUE_AAA2_HDL: {
        char ssid[64];
        MEMSET(ssid, 0, 64);
        int ssid_len = port_wlan_get_ssid(ssid, 64);
        if(ssid_len > 0) {
            MEMCPY(data, ssid, ssid_len);
            hgic_dbg("ap ssid:%s\n", ssid);
        } else {
            hgic_err("ssid_len err");
        }
    }break;
    case CHARACTER_VALUE_AAA3_HDL: {
        char pswd[32];
        MEMSET(pswd, 0, 32);
        int pswd_len = port_wlan_get_pswd(pswd, 32);
        if(pswd_len > 0) {
            rt_strcpy(data, HGIC_AP_PSWD);
            MEMCPY(data, pswd, pswd_len);
            hgic_dbg("ap pswd:%s\n", pswd);
        } else {
            hgic_err("pswd_len err");
        }
    }break;
    case CHARACTER_VALUE_AAA4_HDL: {
        rt_strcpy(data, "-5");
        hgic_dbg("mode:-5\n");
    }break;
    case CHARACTER_VALUE_AAA5_HDL: {
        char mac[6];
        char buff[48];
        rt_memset(buff, 0, sizeof(buff));
        sys_get_ndev_addr(mac);
        hgic_dbg("ble mac:"MACSTR"\n", MAC2STR(mac));
        snprintf(buff, sizeof(buff), "%02X%02X%02X%02X%02X%02X", MAC2STR(mac));
        buff[12] = '&';
        rt_strcpy(&buff[13], "EYMOTOR12FCB99FD224DB2B22F5A7703");
        rt_memcpy(data, buff, sizeof(buff));
        hgic_dbg("AAA5 buff:%s\n", buff);
    }break;
    case CHARACTER_VALUE_AAA6_HDL: {

    }break;
    case CHARACTER_VALUE_AAA7_HDL: {

    }break;
    case CHARACTER_VALUE_AAA8_HDL: {

    }break;
    case CHARACTER_VALUE_AAA9_HDL: {

    }break;
    case CHARACTER_VALUE_AAAA_HDL: {

    }break;
    default:
        break;
    }
}

extern int hgic_iwpriv_set_ssid(char *ifname, char *ssid);
extern int hgic_iwpriv_set_wpapsk(char *ifname, char *wpa_psk);
extern int hgic_iwpriv_set_keymgmt(char *ifname, char *key_mgmt);
extern int hgic_iwpriv_blenc_start(char *ifname, int start, int channel);

#if(defined MIRACAST_TYPE_ERYANET)
extern void eryanet_server_start(uint8_t mode);
#endif

extern struct rt_wlan_device *wifi_get_dev(void);
/* GATT 服务 write callback */
void hgics_ble_att_write_cb(int hdl, const char *data, int len)
{
    switch (hdl) {
    case CHARACTER_VALUE_AAA1_HDL: {

    }break;
    case CHARACTER_VALUE_AAA2_HDL: {
        rt_memset(wlan_data.ssid_data, 0, sizeof(wlan_data.ssid_data));
        rt_memcpy(wlan_data.ssid_data, data, len);
        hgic_dbg("ssid:%s\n", wlan_data.ssid_data);
    }break;
    case CHARACTER_VALUE_AAA3_HDL: {
        rt_memset(wlan_data.pswd_data, 0, sizeof(wlan_data.pswd_data));
        rt_memcpy(wlan_data.pswd_data, data, len);
        hgic_dbg("pswd:%s\n", wlan_data.pswd_data);
    }break;
    case CHARACTER_VALUE_AAA4_HDL: {
//        __android_task_exe();
    }break;
    case CHARACTER_VALUE_AAA5_HDL: {
#if(defined BLE_MODE && BLE_MODE == BLE_MODE_AP)
            __ios_task_exe();
#else
            if(data[0] == 0) { // Android
                hgic_dbg("dev: Android");
                hgic_gatt_indicate(CHARACTER_VALUE_AAA4_HDL, "-1", 2);
            } else if (data[0] == 1) { // IOS
                hgic_dbg("dev: IOS");
                __ios_task_exe();
            }
#endif
    }break;
    case CHARACTER_VALUE_AAA6_HDL: {

    }break;
    case CHARACTER_VALUE_AAA7_HDL: {
    }break;
    case CHARACTER_VALUE_AAA8_HDL: {

    }break;
    case CHARACTER_VALUE_AAA9_HDL: {

    }break;
    case CHARACTER_VALUE_AAAA_HDL: {

    }break;
    default:
        break;
    }
}



static void android_task(void *param)
{
    rt_err_t err = RT_EOK;
    cJSON *root = NULL;
    char *json_str = NULL;
#if 1
    err = rt_wlan_set_mode(WLAN_DEV_NAME, RT_WLAN_STATION);
    if(err != RT_EOK) {
        hgic_err("wifi set mode failed");
    }
    err = rt_wlan_connect(wlan_data.ssid_data, wlan_data.pswd_data);
    if(err != RT_EOK) {
        hgic_err("wifi connect mode failed");
    }
    rt_thread_mdelay(1000);
#else
    rt_err_t err = RT_EOK;
    hgic_dbg("join ssid:%s pswd:%s\n", wlan_data.ssid_data, wlan_data.pswd_data);
    hgic_iwpriv_set_ssid("w0", wlan_data.ssid_data);
    hgic_iwpriv_set_wpapsk("w0", wlan_data.pswd_data);

    hgic_iwpriv_set_keymgmt("w0", "NONE");
    hgic_iwpriv_blenc_start("w0", 3, 38);
    hgics_wpacli_disable_network("w0");
    hgics_wpacli_enable_network("w0");
#endif
#ifdef PKG_USING_CJSON
    /* 创建cJSON对象 */
    root = cJSON_CreateObject();    /* 创建一个cJSON对象，要用 cJSON_Delete 释放内存 */
    cJSON_AddStringToObject(root, "fun", "hotspot");
    cJSON_AddStringToObject(root, "type", err == RT_EOK ? "0" : "3");
    json_str = cJSON_PrintUnformatted(root);
    if(json_str != NULL)
    {
        hgic_dbg("JSON buffer:%s\n", json_str);
        hgic_gatt_indicate(CHARACTER_VALUE_AAA7_HDL, json_str, rt_strlen(json_str));
        cJSON_free(json_str);
        json_str = NULL;
    }
    /* 释放内存 */
    if(root != NULL)
        cJSON_Delete(root); // 防止内存泄露，会把下面所有的子节点都释放
#endif /* PKG_USING_CJSON */
#if(defined MIRACAST_TYPE_ERYANET)
    eryanet_server_start(1);
#endif
__exit:
    android_task_flag = 0;
    rt_thread_delete(rt_thread_self());
}
static void __android_task_exe(void)
{
    if(android_task_flag == 0) {
        android_task_flag = 1;
        rt_thread_t th = rt_thread_create("Android", android_task, NULL, 4096, 19, 25);
        if (th) {
            rt_thread_startup(th);
        }
    }
}

extern bool server_wait_ready(uint32_t timeout);
static void ios_task(void *param)
{
//    rt_err_t err = RT_EOK;
//    err = rt_wlan_set_mode(WLAN_DEV_NAME, RT_WLAN_AP);
//    if(err != RT_EOK) {
//        hgic_err("wifi set mode failed");
//    }
#if(defined MIRACAST_TYPE_ERYANET)
    eryanet_server_start(0);

    if(!server_wait_ready(rt_tick_from_millisecond(1000))) {
        hgic_err("waitting server ready evt timeout\n");
        goto __exit;
    }
#endif
    hgic_gatt_indicate(CHARACTER_VALUE_AAA4_HDL, "-5", 2);
//    rt_thread_delay(10000);
//    hgic_iwpriv_blenc_start(HGICS_IF_NAME, 0, 38); //stop BLE
__exit:
    hgic_dbg("exit\n");
    ios_task_flag = 0;
    rt_thread_delete(rt_thread_self());
}
static void __ios_task_exe(void)
{
    if(ios_task_flag == 0) {
        ios_task_flag = 1;
        rt_thread_t th = rt_thread_create("IOS", ios_task, NULL, 4096, 19, 25);
        if (th) {
            rt_thread_startup(th);
        }
    }
}
#endif /* MIRACAST_TYPE_ERYANET */
