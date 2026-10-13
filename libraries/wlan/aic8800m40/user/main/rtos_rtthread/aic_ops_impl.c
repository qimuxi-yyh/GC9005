/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-11-21     huyt       the first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include <rtdbg.h>

#include <rwnx_msg_tx.h>

#ifndef aic_dbg
#define aic_dbg(fmt, ...) rt_kprintf("%s:%d::"fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#endif

#ifndef aic_err
#define aic_err(fmt, ...) rt_kprintf("%s:%d::"fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#endif

#ifndef MAC2STR
#define MAC2STR(a) (a)[0]&0xff, (a)[1]&0xff, (a)[2]&0xff, (a)[3]&0xff, (a)[4]&0xff, (a)[5]&0xff
#define MACSTR "%02x:%02x:%02x:%02x:%02x:%02x"
#define COMPACT_MACSTR "%02x%02x%02x%02x%02x%02x"
#endif

extern struct aic_sdio_dev *g_sdio_dev;
#define CLI_RWNX_HW     g_sdio_dev->rwnx_hw

struct wifi_state {
    struct rt_wlan_device *dev;
    uint16_t drv_inited : 1;
    uint16_t connected : 1;
    uint16_t listen_enable : 1;
    uint16_t ble_inited : 1;
    uint16_t mode : 3;
    uint16_t : 9;
//    unsigned char remote_mac[6];
//    struct umac_config umac_cfg;
//    rt_thread_t event_task;
//    rt_thread_t p2p_task;
//    struct rt_messagequeue eventq;
//    struct rt_event evt_init;
//    struct rt_semaphore sem_p2p;
//    rt_uint8_t msg_pool[1024];/* 消息队列中用到的放置消息的内存池 */
};
static struct wifi_state g_wifi_state = {0};
#define GET_WIFI_STATE()    (&g_wifi_state)

struct rt_wlan_device *wifi_get_dev(void)
{
    return GET_WIFI_STATE()->dev;
}

static inline unsigned int __wifi_init_check(void)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    if(wifi->drv_inited == 0) {
        aic_err("WIFI Driver not inited!\n");
    }
    return wifi->drv_inited;
}

static inline void __wifi_deinit_done(void)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    wifi->drv_inited = 0;
    wifi->dev = NULL;
}

//void aic_event_cb(int event, const char *data, uint32_t len)
//{
//    struct wifi_state *wifi = GET_WIFI_STATE();
//    aic_dbg("event id:%d", event);
//    rt_wlan_dev_indicate_event_handle(wifi->dev, event, (struct rt_wlan_buff *)data);
//}

extern int wifi_if_sdio_init(void);
rt_err_t aic_8800xxx_init(struct rt_wlan_device *wlan)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    rt_err_t result = RT_EOK;
    aic_dbg("aic_8800xxx_init ....\n");
    if(wlan == RT_NULL)
    {
        aic_err("Invalid parameter!\n");
        return -RT_EINVAL;
    }
    if(!__wifi_init_check()) {
        aic_dbg("Enter, for RT-Thread,%s,%s\n", __DATE__, __TIME__);

//        /* 初始化消息队列 */
//        result = rt_mq_init(&wifi->eventq,
//                            "mqt",
//                            &wifi->msg_pool[0],      /* 内存池指向 msg_pool */
//                            sizeof(struct hgic_wifi_event), /* 每个消息的大小 */
//                            sizeof(wifi->msg_pool),  /* 内存池的大小是 msg_pool 的大小 */
//                            RT_IPC_FLAG_PRIO);              /* 如果有多个线程等待，优先级大小的方法分配消息 */
//        ASSERT(result == RT_EOK);
//        wifi->event_task = rt_thread_create("wifi_evt",
//                                            hgic_wifi_event_task, wifi,
//                                            THREAD_STACK_SIZE,
//                                            THREAD_PRIORITY, THREAD_TIMESLICE);
//        ASSERT(wifi->event_task != RT_NULL);
//        rt_thread_startup(wifi->event_task);
//        aic_event_cb_register((void *)aic_event_cb);
        wifi_if_sdio_init();
        wifi->dev = wlan;
        wifi->drv_inited = 1;
        aic_dbg("Leave\n");
    } else {
        aic_dbg("Already inited!\n");
    }
    return RT_EOK;
}

rt_err_t aic_8800xxx_set_mode(struct rt_wlan_device *wlan, rt_wlan_mode_t mode)
{
    int ret = 0;
    struct wifi_state *wifi = GET_WIFI_STATE();
    aic_dbg("***Set mode:%d***\n", mode);

    switch(mode){
        case RT_WLAN_STATION: {
        }break;
        case RT_WLAN_AP: {
            ret = rwnx_send_fhcustmsg_start_ap_req(CLI_RWNX_HW, "SXW_AP", "12345678");
            if (ret) {
                DBG_APP_ERR("rwnx_send_fhcustmsg_start_ap_req fail: %d\n", ret);
                return -RT_ERROR;
            }
        }break;
        case RT_WLAN_P2P: {
        }break;
        default:
           aic_err("aic_8800xxx_set_mode - Bad mode: %d\n", mode);
           break;
    }
    aic_dbg("Leave\n");
    return RT_EOK;
}

rt_err_t aic_8800xxx_scan(struct rt_wlan_device *wlan, struct rt_scan_info *scan_info)
{
    int ret;

    ret = rwnx_send_fhcustmsg_scan_req(CLI_RWNX_HW);
    if (ret) {
        aic_err("fhcustmsg_scan_req fail: %d\n", ret);
        return -RT_ERROR;
    }
    aic_dbg("scanning...\n");
    return RT_EOK;
}

rt_err_t aic_8800xxx_join(struct rt_wlan_device *wlan, struct rt_sta_info *sta_info)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    struct rt_wlan_buff buff = {0};
    struct rt_wlan_info info = {0};
    int ret = 0;
    aic_dbg("Security ssid %s,key:%s\n", sta_info->ssid.val, sta_info->key.val);
    if(!__wifi_init_check()) {
       return -RT_ERROR;
    }
    if(wlan == NULL || sta_info == NULL) {
        aic_err("Invalid param!\n");
        return -RT_EINVAL;
    }
    ret = rwnx_send_fhcustmsg_connect_req(CLI_RWNX_HW, sta_info->ssid.val, sta_info->key.val);
    if (ret) {
        aic_err("fhcustmsg_connect_req fail: %d\n", ret);
        return -RT_ERROR;
    }
    aic_dbg("connecting...\n");
    return RT_EOK;
}

rt_err_t aic_8800xxx_softap(struct rt_wlan_device *wlan, struct rt_ap_info *ap_info)
{
    (void *)wlan;
    (void *)ap_info;
    aic_err("Not support!\n");
    return RT_EOK;
}

rt_err_t aic_8800xxx_disconnect(struct rt_wlan_device *wlan)
{
    (void *)wlan;
    int ret;
    ret = rwnx_send_fhcustmsg_disconnect_req(CLI_RWNX_HW);
    if (ret) {
        aic_err("fhcustmsg_disconnect_req fail: %d\n", ret);
        return -RT_ERROR;
    }
    aic_dbg("disconnecting...\n");
    return RT_EOK;
}

rt_err_t aic_8800xxx_ap_stop(struct rt_wlan_device *wlan)
{
    (void *)wlan;
//    wifi_off();
    return RT_EOK;
}

rt_err_t aic_8800xxx_ap_deauth(struct rt_wlan_device *wlan, unsigned char mac[])
{
    (void *)wlan;
    (void *)mac;
    aic_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t aic_8800xxx_scan_stop(struct rt_wlan_device *wlan)
{
    (void *)wlan;
    aic_err("Not support!\n");
    return -RT_ERROR;
}

int aic_8800xxx_get_rssi(struct rt_wlan_device *wlan)
{
    (void *)wlan;
//    return aic_get_rssi();
    return 0;
}

rt_err_t aic_8800xxx_set_powersave(struct rt_wlan_device *wlan, int level)
{
    (void *)wlan;
    (void *)level;
    aic_err("Not support!\n");
    return -RT_ERROR;
}

int aic_8800xxx_get_powersave(struct rt_wlan_device *wlan)
{
    (void *)wlan;
    aic_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t aic_8800xxx_cfg_promisc(struct rt_wlan_device *wlan, rt_bool_t start)
{
    (void *)wlan;
    (void *)start;
    aic_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t aic_8800xxx_cfg_filter(struct rt_wlan_device *wlan, struct rt_wlan_filter *filter)
{
    (void *)wlan;
    (void *)filter;
    aic_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t aic_8800xxx_cfg_mgnt_filter(struct rt_wlan_device *wlan, rt_bool_t start)
{
    (void *)wlan;
    (void *)start;
    aic_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t aic_8800xxx_set_channel(struct rt_wlan_device *wlan, int channel)
{
    (void *)wlan;
    (void *)channel;
    aic_err("Not support!\n");
    return -RT_ERROR;
}

int aic_8800xxx_get_channel(struct rt_wlan_device *wlan)
{
    (void *)wlan;
    aic_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t aic_8800xxx_set_country(struct rt_wlan_device *wlan, rt_country_code_t country_code)
{
    (void *)wlan;
    (void *)country_code;
    aic_err("Not support!\n");
    return -RT_ERROR;
}

rt_country_code_t aic_8800xxx_get_country(struct rt_wlan_device *wlan)
{
    (void *)wlan;
    aic_err("Not support!\n");
    return -RT_ERROR;
}

#define MAC_FMT "%02x:%02x:%02x:%02x:%02x:%02x"
rt_err_t aic_8800xxx_set_mac(struct rt_wlan_device *wlan, rt_uint8_t mac[])
{
    int ret = RT_EOK;
    ret = rwnx_send_fhcustmsg_set_mac_addr_req(CLI_RWNX_HW, mac);
    if (ret) {
        aic_err("fhcustmsg_set_mac_addr_req fail: %d\n", ret);
        return -RT_ERROR;
    }
    aic_dbg("set mac "MAC_FMT" success\n", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return RT_EOK;
}

rt_err_t aic_8800xxx_get_mac(struct rt_wlan_device *wlan, rt_uint8_t mac[])
{
    int ret = RT_EOK;
    struct fhcustmsg_mac_addr_cfm cfm;
    ret = rwnx_send_fhcustmsg_get_mac_addr_req(CLI_RWNX_HW, &cfm);
    if (ret) {
        aic_err("fhcustmsg_get_mac_addr_req fail: %d\n", ret);
        return -RT_ERROR;
    }
    aic_dbg("mac: "MAC_FMT"\n", cfm.mac_addr[0], cfm.mac_addr[1], cfm.mac_addr[2], cfm.mac_addr[3], cfm.mac_addr[4], cfm.mac_addr[5]);
    rt_memcpy(mac, cfm.mac_addr, 6);
    return RT_EOK;
}

int aic_8800xxx_recv(struct rt_wlan_device *wlan, void *buff, int len)
{
    (void *)wlan;
    (void *)buff;
    (void *)len;
    aic_err("Not support!\n");
    return -RT_ERROR;
}
//int sys_wifi_report_data(void *buff, int len)
//{
//    struct wifi_state *wifi = GET_WIFI_STATE();
//    rt_err_t ret = RT_EOK;
//    ret = rt_wlan_dev_report_data(wifi->dev, buff, len);
//    if(ret != RT_EOK)
//    {
//        aic_err("report data err\n");
//        return 0;
//    }
//    return len;
//}

extern int netal_eth_protocol_send(uint8_t *buff, int len);
int aic_8800xxx_send(struct rt_wlan_device *wlan, void *buff, int len)
{
    (void *)wlan;
#ifdef RT_WLAN_PROT_LWIP_PBUF_FORCE
    aic_err("Not support!\n");
#else
    netal_eth_protocol_send(buff, len);
#endif
    return len;
}

int aic_8800xxx_send_raw_frame(struct rt_wlan_device *wlan, void *buff, int len)
{
    (void *)wlan;
    (void *)buff;
    (void *)len;
    aic_err("Not support!\n");
    return -RT_ERROR;
}

int aic_8800xxx_get_fast_info(void *data)
{
    (void *)data;
    aic_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t aic_8800xxx_fast_connect(void *data, rt_int32_t len)
{
    (void *)data;
    (void *)len;
    aic_err("Not support!\n");
    return -RT_ERROR;
}




