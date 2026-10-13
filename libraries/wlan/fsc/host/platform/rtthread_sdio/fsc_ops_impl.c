#include <string.h>
#include <rtthread.h>
#include <rtdbg.h>

#include "wifi.h"
#include "sdio_port.h"

#include "port_bw_xxxx.h"

#include <posix/stdlib.h>
#include "lwip/pbuf.h"
#include <lwip/netif.h>
#include <porting.h>
#include <fhost_api.h>
#include <wlan_if.h>
#include "net_al.h"
#include "fsc_os_defs.h"

#ifndef MAC2STR
#define MAC2STR(a) (a)[0]&0xff, (a)[1]&0xff, (a)[2]&0xff, (a)[3]&0xff, (a)[4]&0xff, (a)[5]&0xff
#define MACSTR "%02x:%02x:%02x:%02x:%02x:%02x"
#define COMPACT_MACSTR "%02x%02x%02x%02x%02x%02x"
#endif

#ifdef NULL
#undef NULL
#define NULL 0
#endif

struct country_transform {
    char *type;
    int type_value;
};

struct umac_config {
    unsigned char  hg0[1024];
    unsigned char  hg1[1024];
};

struct fsc_wifi_event {
    unsigned int mode;
    unsigned int event;
    unsigned char *data;
    unsigned int data_len;
    char ifname[32];
    char mac_addr[RT_WLAN_BSSID_MAX_LENGTH];
};
struct wifi_state {
    struct rt_wlan_device *dev;
    uint32_t drv_inited : 1;
    uint32_t mode : 3;
    uint16_t connected : 1;
    uint32_t : 3;
    uint32_t rssi : 8;
    uint32_t : 16;
    rt_thread_t event_task;
    struct rt_messagequeue eventq;
    struct rt_event evt_init;
    rt_uint8_t msg_pool[1024];/* 消息队列中用到的放置消息的内存池 */
};

static struct wifi_state g_wifi_state = {0};
#define GET_WIFI_STATE()    (&g_wifi_state)

static inline unsigned int __wifi_init_check(void)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    if(wifi->drv_inited == 0) {
        fsc_err("WIFI Driver not inited!\n");
    }
    return wifi->drv_inited;
}

static void wifi_connected_report(void)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    unsigned char *result_buff = NULL;
    struct rt_wlan_buff buff = {0};
    struct rt_wlan_info info = {0};

    result_buff = MALLOC(4096);
//    if(result_buff == NULL) {
//        fsc_err("malloc buff failed!\n");
//        return;
//    }
//    MEMSET(result_buff, 0, 4096);
//    hgics_wpacli_get_status(HGICS_IF_NAME, result_buff, 4096);
//
//    MEMSET(&info, 0, sizeof(struct rt_wlan_info));
//    hgics_wpacli_get_status(HGICS_IF_NAME, result_buff, 4096);
//    str_parse_wifi_state(result_buff, &info);

    buff.data = &info;
    buff.len = sizeof(struct rt_wlan_info);
    wifi->connected = 1;
    rt_wlan_dev_indicate_event_handle(wifi->dev, RT_WLAN_DEV_EVT_CONNECT, &buff);
    FREE(result_buff);
}
static void sta_connect_fail(void)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    wifi->connected = 0;
    rt_wlan_dev_indicate_event_handle(wifi->dev, RT_WLAN_DEV_EVT_CONNECT_FAIL, NULL);
}

static void wifi_discon_report(void)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    wifi->connected = 0;
    rt_wlan_dev_indicate_event_handle(wifi->dev, RT_WLAN_DEV_EVT_DISCONNECT, NULL);
}

static void ap_stop_indicate(void)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    rt_wlan_dev_indicate_event_handle(wifi->dev, RT_WLAN_DEV_EVT_AP_STOP, NULL);
}

static void wifi_key_error_indicate(void)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    struct rt_wlan_buff buff;
    int reason=(1UL << 4);
    buff.len = sizeof(reason);
    buff.data = (void *)&reason;
    wifi->connected = 0;
    rt_wlan_dev_indicate_event_handle(wifi->dev, RT_WLAN_DEV_EVT_CONNECT_FAIL, &buff);
}

static void ap_assoc_indicate(unsigned char *sta_mac)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    struct rt_wlan_buff buff;
    struct rt_wlan_info sta_info;
    MEMSET(&sta_info, 0, sizeof(struct rt_wlan_info));
    MEMCPY(sta_info.bssid, sta_mac, 6);
    buff.len = sizeof(sta_info);
    buff.data = (void *)&sta_info;
    fsc_dbg("Assoc with "MACSTR"\n", MAC2STR(sta_mac));
    rt_wlan_dev_indicate_event_handle(wifi->dev, RT_WLAN_DEV_EVT_AP_ASSOCIATED, &buff);
}

static void ap_disassoc_indicate(unsigned char *sta_mac)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    struct rt_wlan_buff buff;
    struct rt_wlan_info sta_info;
    MEMCPY(sta_info.bssid, sta_mac, 6);
    buff.len = sizeof(sta_info);
    buff.data = (void *)&sta_info;
    fsc_dbg("Disassoc with "MACSTR"\n", MAC2STR(sta_mac));
    rt_wlan_dev_indicate_event_handle(wifi->dev, RT_WLAN_DEV_EVT_AP_DISASSOCIATED, &buff);
}
void fsc_wifi_event_cb(AIC_WIFI_EVENT evtId, aic_wifi_event_data *data)
{
    struct fsc_wifi_event evt;
    struct wifi_state *wifi = GET_WIFI_STATE();

    fsc_dbg("event id:%d", evtId);
    evt.event = evtId;
    evt.data = NULL;
    evt.data_len = 0;
    evt.mode = wifi->mode;
    STRCPY(evt.ifname, "w0");
    MEMCPY(evt.mac_addr, aic_get_bssid(), sizeof(evt.mac_addr));
    rt_mq_send(&wifi->eventq, &evt, sizeof(struct fsc_wifi_event));
}
static void fsc_wifi_event_task(void *usrdata)
{
    struct wifi_state *wifi = (struct wifi_state *)usrdata;
    struct fsc_wifi_event evt;
    rt_err_t ret;

    while(1)
    {
        MEMSET(&evt, sizeof(struct fsc_wifi_event), 0);
        ret = (rt_err_t)rt_mq_recv(&wifi->eventq, (void *)&evt, sizeof(struct fsc_wifi_event), RT_WAITING_FOREVER);
#if RT_VER_NUM >= 0x50001
        if ((rt_ssize_t)ret == sizeof(struct fsc_wifi_event))
        {
            ret = RT_EOK;
        }
#endif
        if (ret != RT_EOK) {
            fsc_err("recv error!\n");
            continue;
        }
        switch(evt.event)
        {
            case JOIN_SUCCESS_EVENT:{
                if(evt.mode == RT_WLAN_STATION) {
                    fsc_dbg("STA MODE:%s Connected! bssid:["MACSTR"]\r\n", evt.ifname, MAC2STR((char *)evt.mac_addr));
                    wifi_connected_report();
                } else if(evt.mode == RT_WLAN_AP) {
                    fsc_dbg("AP MODE:%s Connected! bssid:["MACSTR"]\r\n", evt.ifname, MAC2STR((char *)evt.mac_addr));
                    ap_assoc_indicate(evt.mac_addr);
                } else if(evt.mode == RT_WLAN_P2P) {
                    fsc_dbg("P2P MODE:%s Connected! bssid:["MACSTR"]\r\n", evt.ifname, MAC2STR((char *)evt.mac_addr));
                    wifi_connected_report();
                } else {
                    fsc_err("Unknow state:%d\n", evt.mode);
                }
            }break;
            case JOIN_FAIL_EVENT:{
                fsc_dbg("join failed.\n");
            }break;
            case STA_DISCONNECT_EVENT:{
                PRINTF("%s MODE:disconnected!\r\n", (evt.mode == RT_WLAN_STATION ? "STA" : (evt.mode == RT_WLAN_AP ? "AP" : "P2P")));
                if(evt.mode == RT_WLAN_STATION) {
                    if(wifi->connected != 1){
                        sta_connect_fail();
                    } else {
                        wifi_discon_report();
                    }
                } else if(evt.mode == RT_WLAN_AP) {
                    ap_disassoc_indicate(evt.mac_addr);
                } else if(evt.mode == RT_WLAN_P2P) {
                    if(wifi->connected != 1){
                        sta_connect_fail();
                    } else {
                        wifi_discon_report();
                    }
                } else {
                    fsc_err("Unknow state:%d\n", evt.mode);
                }
            }break;
            case FSC_EVENT_AP_START:{
                rt_wlan_dev_indicate_event_handle(wifi->dev, RT_WLAN_DEV_EVT_AP_START, NULL);
            }break;
            case FSC_EVENT_AP_STOP:{
                rt_wlan_dev_indicate_event_handle(wifi->dev, RT_WLAN_DEV_EVT_AP_STOP, NULL);
            }break;
            default:
                fsc_dbg("Recv unknow event:%d\n", evt.event);
                break;
        }
        if(evt.data) {
            FREE(evt.data);
        }
    }
}
#define THREAD_PRIORITY         25
#define THREAD_STACK_SIZE       2048
#define THREAD_TIMESLICE        5
static int fsc_wifi_init(void)
{
    int ret = 0;
    rt_err_t result;
    struct wifi_state *wifi = GET_WIFI_STATE();
    /* 初始化消息队列 */
    result = rt_mq_init(&wifi->eventq,
                        "mqt",
                        &wifi->msg_pool[0],      /* 内存池指向 msg_pool */
                        sizeof(struct fsc_wifi_event), /* 每个消息的大小 */
                        sizeof(wifi->msg_pool),  /* 内存池的大小是 msg_pool 的大小 */
                        RT_IPC_FLAG_PRIO);              /* 如果有多个线程等待，优先级大小的方法分配消息 */
    ASSERT(result == RT_EOK);

//    rt_event_init(&wifi->evt_init, "evt_init", RT_IPC_FLAG_PRIO);

    wifi->event_task = rt_thread_create("wifi_evt",
                                        fsc_wifi_event_task, wifi,
                                        THREAD_STACK_SIZE,
                                        THREAD_PRIORITY, THREAD_TIMESLICE);
    ASSERT(wifi->event_task != RT_NULL);
    rt_thread_startup(wifi->event_task);
    return 0;
}

rt_err_t fsc_bwxxxx_init(struct rt_wlan_device *wlan)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    fsc_dbg("fsc_bwxxxx_init ....\n");
    if(wlan == RT_NULL)
    {
        fsc_err("Invalid parameter!\n");
        return -RT_EINVAL;
    }
    if(!__wifi_init_check()) {
        fsc_dbg("Enter, for RT-Thread,%s,%s\n", __DATE__, __TIME__);
        fsc_wifi_init();
        mmpAicWifiDriverRegister();
        wifi->dev = wlan;
        wifi->drv_inited = 1;
        fsc_dbg("Leave\n");
    } else {
        fsc_dbg("Already inited!\n");
    }
    return RT_EOK;
}

void change_priority(void)
{
    rt_err_t result;
    rt_thread_t thread = rt_thread_self();
    int new_priority = 14;
 
    result = rt_thread_control(thread, RT_THREAD_CTRL_CHANGE_PRIORITY, &new_priority);
    if (result == RT_EOK)
    {
        fsc_dbg("success, priority now: %d\n", new_priority);
    }
    else
    {
        fsc_err("fail. %d\n", result);
    }
}
 

rt_err_t fsc_bwxxxx_set_mode(struct rt_wlan_device *wlan, rt_wlan_mode_t mode)
{
    int ret = 0;
    struct wifi_state *wifi = GET_WIFI_STATE();
    fsc_dbg("***Set mode:%d***\n", mode);
    
    switch(mode){
        case RT_WLAN_STATION: {
            ret = wifi_on(WIFI_MODE_STA);
            if(ret == AIC_SUCCESS) {
                wifi->mode = RT_WLAN_STATION;
            }
        }break;
        case RT_WLAN_AP: {
            wifi_on(WIFI_MODE_AP);
            if(ret == AIC_SUCCESS){
                wifi->mode = RT_WLAN_AP;
            }
        }break;
        case RT_WLAN_P2P: {
            wifi_on(WIFI_MODE_P2P);
            if(ret == AIC_SUCCESS){
                wifi->mode = RT_WLAN_P2P;
            }
        }break;
        default:              
           fsc_err("fsc_bwxxxx_set_mode - Bad mode: %d\n", mode);
           break;
    }
    fsc_dbg("Leave\n");
    return RT_EOK;
}

rt_err_t fsc_bwxxxx_scan(struct rt_wlan_device *wlan, struct rt_scan_info *scan_info)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    int nb_res, fvif_idx = 0, found = 0;
    struct mac_scan_result result;
    struct fhost_cntrl_link *link = fhost_cntrl_cfgrwnx_link_open();
    if (link == NULL) {
        fsc_err("Failed to open link with control task\n");
        return -RT_ERROR;
    }
    // Reset STA interface (this will end previous wpa_supplicant task)
    if (fhost_set_vif_type(link, fvif_idx, VIF_UNKNOWN, false) ||
        fhost_set_vif_type(link, fvif_idx, VIF_STA, false)) {
        fhost_cntrl_cfgrwnx_link_close(link);
        fsc_err("Failed to set vif type\n");
        return -RT_ERROR;
    }

    nb_res = fhost_scan(link, fvif_idx, NULL);
    fsc_dbg("Got %d scan results\n", nb_res);

    nb_res = 0;
    while(fhost_get_scan_results(link, nb_res++, 1, &result)) {
        result.ssid.array[result.ssid.length] = '\0'; // set ssid string ending

        if(strncmp((char *)result.bssid.array, (char *)scan_info->bssid,6) == 0){
            found = 1;
            wifi->rssi = result.rssi;
        }

        fsc_dbg("(%3d dBm) CH=%3d BSSID=%02x:%02x:%02x:%02x:%02x:%02x SSID=%s\n",
            (int8_t)result.rssi, phy_freq_to_channel(result.chan->band, result.chan->freq),
            ((uint8_t *)result.bssid.array)[0], ((uint8_t *)result.bssid.array)[1],
            ((uint8_t *)result.bssid.array)[2], ((uint8_t *)result.bssid.array)[3],
            ((uint8_t *)result.bssid.array)[4], ((uint8_t *)result.bssid.array)[5],
            (char *)result.ssid.array);
    }

    fhost_cntrl_cfgrwnx_link_close(link);

    return (found ? RT_EOK : -RT_ERROR);
}

rt_err_t fsc_bwxxxx_join(struct rt_wlan_device *wlan, struct rt_sta_info *sta_info)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    struct rt_wlan_buff buff = {0};
    struct rt_wlan_info info = {0};
    fsc_dbg("Security ssid %s,key:%s\n", sta_info->ssid.val, sta_info->key.val);
    if(!__wifi_init_check()) {
       return -RT_ERROR;
    }
    if(wlan == NULL || sta_info == NULL) {
        fsc_err("Invalid param!\n");
        return -RT_EINVAL;
    }
    if(wpa_sta_connect(sta_info->ssid.val, sta_info->key.val, 5000) != 0)
    {
        return -RT_ETIMEOUT;
    }
    info.channel = aic_get_channel();
    struct ap_ssid *pssid = aic_get_ssid();
    info.ssid.len = (pssid->length <= RT_WLAN_SSID_MAX_LENGTH ? pssid->length : (RT_WLAN_SSID_MAX_LENGTH));
    MEMCPY(info.ssid.val, pssid->array, info.ssid.len);
    struct mac_addr *pbssid = aic_get_bssid();
    MEMCPY(info.bssid, pbssid->array, 6);
    fsc_dbg("sta_info ch:%d ssid:%s bssid:"MACSTR"\n", info.channel, info.ssid.val,
                                                        info.bssid[0],
                                                        info.bssid[1],
                                                        info.bssid[2],
                                                        info.bssid[3],
                                                        info.bssid[4],
                                                        info.bssid[5]);

    memset(&info, 0, sizeof(struct rt_wlan_info));
    buff.data = &info;
    buff.len = sizeof(struct rt_wlan_info);
    rt_wlan_dev_indicate_event_handle(wifi->dev, RT_WLAN_DEV_EVT_CONNECT, &buff);
    return RT_EOK;
}

static int fsc_wifi_modify_config(char *ifname, struct umac_config *conf, char *cmd)
{
    (void *)ifname;
    (void *)conf;
    (void *)cmd;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t fsc_bwxxxx_softap(struct rt_wlan_device *wlan, struct rt_ap_info *ap_info)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    fsc_dbg("-- fsc_bwxxxx_softap --\n");
    if(wifi->mode == RT_WLAN_AP){
        aic_wlan_start_default_ap();
    }else {
        aic_wlan_start_p2p("martin_test1", "martin_test2", "888888ch");
    }

    return RT_EOK;
}

rt_err_t fsc_bwxxxx_disconnect(struct rt_wlan_device *wlan)
{
    (void *)wlan;
    wifi_off();
    return RT_EOK;
}

rt_err_t fsc_bwxxxx_ap_stop(struct rt_wlan_device *wlan)
{
    (void *)wlan;
    wifi_off();
    return RT_EOK;
}

rt_err_t fsc_bwxxxx_ap_deauth(struct rt_wlan_device *wlan, unsigned char mac[])
{
    (void *)wlan;
    (void *)mac;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t fsc_bwxxxx_scan_stop(struct rt_wlan_device *wlan)
{
    (void *)wlan;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

int fsc_bwxxxx_get_rssi(struct rt_wlan_device *wlan)
{
    (void *)wlan;
    return aic_get_rssi();
}

rt_err_t fsc_bwxxxx_set_powersave(struct rt_wlan_device *wlan, int level)
{
    (void *)wlan;
    (void *)level;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

int fsc_bwxxxx_get_powersave(struct rt_wlan_device *wlan)
{
    (void *)wlan;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t fsc_bwxxxx_cfg_promisc(struct rt_wlan_device *wlan, rt_bool_t start)
{
    (void *)wlan;
    (void *)start;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t fsc_bwxxxx_cfg_filter(struct rt_wlan_device *wlan, struct rt_wlan_filter *filter)
{
    (void *)wlan;
    (void *)filter;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t fsc_bwxxxx_cfg_mgnt_filter(struct rt_wlan_device *wlan, rt_bool_t start)
{
    (void *)wlan;
    (void *)start;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t fsc_bwxxxx_set_channel(struct rt_wlan_device *wlan, int channel)
{
    (void *)wlan;
    (void *)channel;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

int fsc_bwxxxx_get_channel(struct rt_wlan_device *wlan)
{
    (void *)wlan;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t fsc_bwxxxx_set_country(struct rt_wlan_device *wlan, rt_country_code_t country_code)
{
    (void *)wlan;
    (void *)country_code;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

rt_country_code_t fsc_bwxxxx_get_country(struct rt_wlan_device *wlan)
{
    (void *)wlan;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t fsc_bwxxxx_set_mac(struct rt_wlan_device *wlan, rt_uint8_t mac[])
{
    (void *)wlan;
    (void *)mac;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t fsc_bwxxxx_get_mac(struct rt_wlan_device *wlan, rt_uint8_t mac[])
{
    wlan_get_mac_addr((unsigned char *)mac);
	fsc_dbg("fhost_mac_addr %02x %02x %02x %02x %02x %02x\r\n", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return RT_EOK;
}

int fsc_bwxxxx_recv(struct rt_wlan_device *wlan, void *buff, int len)
{
    (void *)wlan;
    (void *)buff;
    (void *)len;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}
int sys_wifi_report_data(void *buff, int len)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    rt_err_t ret = RT_EOK;
    ret = rt_wlan_dev_report_data(wifi->dev, buff, len);
    if(ret != RT_EOK)
    {
        fsc_err("report data err\n");
        return 0;
    }
    return len;
}

extern void wifi_send_pbuf(struct pbuf *pbuf);
extern void wifi_send_buff(void *buff, int len);
int fsc_bwxxxx_send(struct rt_wlan_device *wlan, void *buff, int len)
{
    (void *)wlan;
    struct eth_driver_sg sg_list[1];

    sg_list[0].buf = (unsigned int) buff;
    sg_list[0].len = len;
    AIC8800_freertos_send(sg_list, 1, len);

    return len;
}

int fsc_bwxxxx_send_raw_frame(struct rt_wlan_device *wlan, void *buff, int len)
{
    (void *)wlan;
    (void *)buff;
    (void *)len;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

int fsc_bwxxxx_get_fast_info(void *data)
{
    (void *)data;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t fsc_bwxxxx_fast_connect(void *data, rt_int32_t len)
{
    (void *)data;
    (void *)len;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

