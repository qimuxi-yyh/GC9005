#include "wifi.h"
#include "sdio_port.h"
#include <rtthread.h>
#include <string.h>
//#include "utils/wpas_hapd.h"
#include <posix/stdlib.h>
#include "lwip/pbuf.h"
#include "port_bw_xxxx.h"
#include <rtdbg.h>
#include <lwip/netif.h>
#include <porting.h>
#include <fhost_api.h>
#include <wlan_if.h>
#include "net_al.h"

#define AUTH_MODE WPA_AUTH_WPA2_AES
#define REPLY_BUFF_SIZE (4096)
static unsigned char reply_buff[4096];
static rt_wlan_mode_t cur_mode = RT_WLAN_NONE;

#define CONFIG_BUFF_SIZE                (1024)
#define REPLY_BUFF_SIZE                 (4096)
#define AP_INFO_BUFF_SIZE               (2048 * 10)
#define MAX_STA_COUNT                   (AP_INFO_BUFF_SIZE / 200)
#define STATE_STR_CUTDOWN_BUFFER_LEN    (1024)
#ifndef MAC2STR
#define MAC2STR(a) (a)[0]&0xff, (a)[1]&0xff, (a)[2]&0xff, (a)[3]&0xff, (a)[4]&0xff, (a)[5]&0xff
#define MACSTR "%02x:%02x:%02x:%02x:%02x:%02x"
#define COMPACT_MACSTR "%02x%02x%02x%02x%02x%02x"
#endif

#define HUGEIC_TXW801X_WIFI_TYPE 20
#define WIFI_EVT_QUEUE_SIZE 64

#ifdef NULL
#undef NULL
#define NULL 0
#endif

#include "wlan_dev.h"


#define MAX_ARGS 10
struct country_transform {
    char *type;
    int type_value;
};

#define COUNTRY_MAX     7
static struct country_transform country_trans[COUNTRY_MAX] = {
    {"China",       RT_COUNTRY_CHINA},
    {"US",          RT_COUNTRY_UNITED_STATES},
    {"UK",          RT_COUNTRY_UNITED_KINGDOM},
    {"Japan",       RT_COUNTRY_JAPAN},
    {"Canada",      RT_COUNTRY_CANADA},
    {"Australia",   RT_COUNTRY_AUSTRALIA},
    {"Israel",      RT_COUNTRY_ISRAEL},
};

struct umac_config {
    unsigned char  hg0[1024];
    unsigned char  hg1[1024];
};

struct ak_wlan_dev {
    struct of_driver *driver;
    struct sta_info *sta_info;      //connected sta info
    struct rt_ap_info *ap_info;     //connected ap info
    int rssi;                       //connected ap rssi

    int status;
    int msg_count;

//    struct list_head recv_list; // recv from atbm wifi
    void *priv_data;
};

struct wifi_state {
    struct rt_wlan_device *dev;
    uint16_t drv_inited : 1;
    uint16_t connected : 1;
    uint16_t listen_enable : 1;
    uint16_t : 1;
    uint16_t mode : 2;
    uint16_t : 10;
    unsigned char remote_mac[6];
    struct umac_config umac_cfg;
    rt_thread_t  event_task;
    rt_thread_t  p2p_task;
    struct rt_messagequeue eventq;
    struct rt_event evt_init;
    struct rt_semaphore sem_p2p;
    rt_uint8_t msg_pool[1024];/* 消息队列中用到的放置消息的内存池 */
};

struct hgic_wifi_event {
    unsigned int mode;
    unsigned int event;
    char ifname[32];
    char mac_addr[RT_WLAN_BSSID_MAX_LENGTH];
    unsigned char *data;
    unsigned int data_len;
};
static struct wifi_state g_wifi_state = {0};
#define GET_WIFI_STATE()    (&g_wifi_state)
static rt_uint8_t  rssi;

static inline unsigned int __wifi_init_check(void)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    if(wifi->drv_inited == 0) {
        fsc_err("WIFI Driver not inited!\n");
    }
    return wifi->drv_inited;
}

static inline void __wifi_deinit_done(void)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    wifi->drv_inited = 0;
    wifi->dev = NULL;
}

int __wifi_get_netif_ready(void)
{
    struct wifi_state *wifi = GET_WIFI_STATE();
    if(wifi->dev == NULL) {
        fsc_err("wlan_dev not inited!\n");
        return 0;
    }
    if(wifi->dev->flags != 0) {
        return 1;
    }
    return 0;
}



static int hex2num(char c)
{
    if (c >= '0' && c <= '9')
    { return c - '0'; }
    if (c >= 'a' && c <= 'f')
    { return c - 'a' + 10; }
    if (c >= 'A' && c <= 'F')
    { return c - 'A' + 10; }
    return -1;
}

static void str2mac(char *dst, char *src)
{
    int i = 0;
    while (i < 6) {
        if (' ' == *src || ':' == *src || '"' == *src || '\'' == *src) {
            src++;
            continue;
        }
        *(dst + i) = ((hex2num(*src) << 4) | hex2num(*(src + 1)));
        i++;
        src += 2;
    }
}
long rt_thread_sleep(unsigned int tick)
{
    return (long)rt_thread_delay((rt_tick_t)tick);
}

#define THREAD_PRIORITY         25
#define THREAD_STACK_SIZE       2048
#define THREAD_TIMESLICE        5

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
    
    switch(mode){
        case RT_WLAN_STATION: {
            ret = wifi_on(WIFI_MODE_STA);
            if(ret == AIC_SUCCESS) {
                cur_mode = WIFI_MODE_STA;
            }
        }break;
        case RT_WLAN_AP: {
            wifi_on(WIFI_MODE_P2P);
            if(ret == AIC_SUCCESS){
               cur_mode = WIFI_MODE_P2P;
            }
        }break;
        case RT_WLAN_P2P: {
            wifi_on(WIFI_MODE_P2P);
            if(ret == AIC_SUCCESS){
                cur_mode = WIFI_MODE_P2P;
            }
        }break;
        default:              
           fsc_err("fsc_bwxxxx_set_mode - Bad mode: %d\n", mode);
           break;
    }
    return RT_EOK;
}


rt_err_t fsc_bwxxxx_scan(struct rt_wlan_device *wlan, struct rt_scan_info *scan_info)
{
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
                rssi = result.rssi;
            }

            fsc_dbg("(%3d dBm) CH=%3d BSSID=%02x:%02x:%02x:%02x:%02x:%02x SSID=%s\n",
                (int8_t)result.rssi, phy_freq_to_channel(result.chan->band, result.chan->freq),
                ((uint8_t *)result.bssid.array)[0], ((uint8_t *)result.bssid.array)[1],
                ((uint8_t *)result.bssid.array)[2], ((uint8_t *)result.bssid.array)[3],
                ((uint8_t *)result.bssid.array)[4], ((uint8_t *)result.bssid.array)[5],
                (char *)result.ssid.array);


        }

    fhost_cntrl_cfgrwnx_link_close(link);

    if(found){
        return RT_EOK;
    }

    return -RT_ERROR;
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

static int hgic_wifi_modify_config(char *ifname, struct umac_config *conf, char *cmd)
{
    (void *)ifname;
    (void *)conf;
    (void *)cmd;
    fsc_err("Not support!\n");
    return -RT_ERROR;
}

rt_err_t fsc_bwxxxx_softap(struct rt_wlan_device *wlan, struct rt_ap_info *ap_info)
{
    fsc_dbg("-- fsc_bwxxxx_softap --\n");
    if(cur_mode == WIFI_MODE_AP){
        aic_wlan_start_default_ap();
    }else {
        aic_wlan_start_p2p("martin_test1", "martin_test2", "888888ch");
    }

    return RT_EOK;
}

rt_err_t fsc_bwxxxx_disconnect(struct rt_wlan_device *wlan)
{
    wifi_off();
    return RT_EOK;
}

rt_err_t fsc_bwxxxx_ap_stop(struct rt_wlan_device *wlan)
{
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
