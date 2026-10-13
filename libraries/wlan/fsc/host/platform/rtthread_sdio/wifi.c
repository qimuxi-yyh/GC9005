#include <assert.h>
#include "wifi.h"
#include "wlan_if.h"
#include "rwnx_defs.h"
#include "aic_log.h"
#include "sdio_port.h"
#include "rwnx_main.h"
#include "net_al.h"

#if PLATFORM_SUPPORT_RTTHREAD
#if(NET_STACK_SUPPORT_LWIP)
#include "lwip/dhcp.h"
#include "lwip/apps/mdns.h"
#endif
#include <sys/unistd.h>
#include <dhcp_server.h>
#else

#if(NET_STACK_SUPPORT_LWIP)
#include "dhcp.h"
#include "apps/mdns.h"
#endif

#endif

#include "cli_cmd.h"
#include "fhost.h"
#include "fhost_wpa.h"
#include "fhost_config.h"
#include "wifi_driver_event.h"

#if PLATFORM_SUPPORT_ITE
#include "ite/itp.h"
#endif
#include "fsc_os_defs.h"


#define CONFIG_TEST_MAIN_EN 0
#define CONFIG_RTOS_AL_TEST_EN    0

#define AIC_WIFI_EVENT_ENABLE


extern const char *aic_version;
extern const char *aic_date;
extern const char *rlsversion;
extern const char aic_wifi_version[];
extern int g_freertos_init;
extern struct mac_addr  ap_bssid; //The bssid of AP.
extern int16_t   ap_channel;//The channel of AP.

struct ap_ssid remote_ap_ssid;


static WIFIEventHandler_t gRtosWifiEventHandler = NULL; //added by pc.wang 2024/6/12
AIC_WIFI_MODE current_mode = 0;


#ifdef AIC_WIFI_EVENT_ENABLE
static int aic_wifi_scan_status = 0;
#endif

#define AICWF_RELEASE_VERSION       "2022_1206_1914"

struct rwnx_hw *g_rwnx_hw = NULL;

unsigned char g_mac_addr[6] = {0x88, 0x00, 0x33, 0x77, 0x69, 0xcc};

struct netif xnetif[NET_IF_NUM];

aic_wifi_event_cb g_aic_wifi_event_cb = NULL;
wifi_drv_event_cbk aw_aic_wifi_event_cb = NULL;


int dev_mode = WIFI_MODE_UNKNOWN;
int g_wifi_init = 0;
extern uint8_t p2p_started;
extern int8_t ap_rssi;

/*Static IP ADDRESS*/
#define IP_ADDR0   192
#define IP_ADDR1   168
#define IP_ADDR2   1
#define IP_ADDR3   80

/*NETMASK*/
#define NETMASK_ADDR0   255
#define NETMASK_ADDR1   255
#define NETMASK_ADDR2   255
#define NETMASK_ADDR3   0

/*Gateway Address*/
#define GW_ADDR0   192
#define GW_ADDR1   168
#define GW_ADDR2   1
#define GW_ADDR3   1

extern int wlan_sta_connect(uint8_t *ssid, uint8_t *pw, int timeout_ms);
extern void fsc_wifi_event_cb(AIC_WIFI_EVENT evtId, aic_wifi_event_data *data);

int wifi_register_user_event(WIFIEventType_t xEventType, WIFIEventHandler_t xHandler)
{
    (void)xEventType;
    gRtosWifiEventHandler = xHandler;
    return 0;
}

static struct aic_p2p_cfg pre_p2p_cfg;

void temp_isr(void)
{
    AIC_LOG_DEBUG("temp_isr\r\n");
}

void aicwf_get_chipid(void)
{
    struct rwnx_hw *rwnx_hw = g_rwnx_hw;
#if defined(CONFIG_AIC8801)
    rwnx_hw->chipid = PRODUCT_ID_AIC8801;
    AIC_LOG_DEBUG("aicwf chipid: USE AIC8801\r\n");
#elif defined(CONFIG_AIC8800DC)
    rwnx_hw->chipid = PRODUCT_ID_AIC8800DC;
    AIC_LOG_DEBUG("aicwf chipid: USE AIC8800DC\r\n");
#elif defined(CONFIG_AIC8800DW)
    rwnx_hw->chipid = PRODUCT_ID_AIC8800DW;
    AIC_LOG_DEBUG("aicwf chipid: USE AIC8800DW\r\n");
#elif defined(CONFIG_AIC8800D80)
    rwnx_hw->chipid = PRODUCT_ID_AIC8800D80;
    AIC_LOG_DEBUG("aicwf chipid: USE AIC8800D80\r\n");
#else
    AIC_LOG_DEBUG("aicwf chipid: no aic product\r\n");
#endif
}

unsigned int aicwf_is_5g_enable(void)
{
#ifdef USE_5G
    return 1;
#else
    return 0;
#endif
}
static int aic_wifi_open(int mode)
{
    struct rwnx_hw *rwnx_hw = NULL;
    static uint8_t g_wifi_opened = 0;
    int ret = 0;
    //AIC_LOG_DEBUG("Wifilib version:%s\r\n", aic_wifi_get_version());
    AIC_LOG_DEBUG("aic_wifi_open: %d\n", mode);

    if (g_wifi_opened == 0)
    {
#if(PLATFORM_SUPPORT_ITE)
        // pwrkey ens
        platform_pwr_en_pin_init();
        platform_pwr_en_pin_set(0);
        rtos_task_suspend(10);
        platform_pwr_en_pin_set(1);
#endif
        // alloc structs
        rwnx_hw = rtos_malloc(sizeof(struct rwnx_hw));
        if (rwnx_hw == NULL) {
            AIC_LOG_ERROR("rwnx_hw alloc failed\r\n");
            return -1;
        }
        MEMSET(rwnx_hw, 0, sizeof(struct rwnx_hw));
        g_rwnx_hw = rwnx_hw;
        rwnx_hw->mode = mode;
        aicwf_get_chipid();
#ifdef CONFIG_SDIO_SUPPORT
		sdio_host_init(rwnx_hw, temp_isr);
#endif
#ifdef CONFIG_USB_SUPPORT
		aic_usb_host_init(rwnx_hw);
#endif
        fhost_init(rwnx_hw);
        rwnx_cmd_mgr_init(&rwnx_hw->cmd_mgr);
        ret = rwnx_fdrv_init(rwnx_hw);
		
		if(ret){
		   AIC_LOG_INFO("rwnx_fdrv_init  failed. ret:%d\n", ret);
		   assert(0);// @martin. 
		}
        aic_cli_cmd_init(rwnx_hw);

		#if 0  //@martin
        tcpip_init(NULL,NULL);
        #endif 

        g_wifi_opened = 1;
    } 
	else 
	{
        rwnx_hw = g_rwnx_hw;
 	}
	if (mode == WIFI_MODE_STA) 
	{
		//rwnx_hw->net_id = wlan_start_sta("Feasycom_D710_2.4G", "feasyc0m", -1);
	}	
	
	wlan_get_mac_addr(g_mac_addr);
	printk("fhost_mac_addr %02x %02x %02x %02x %02x %02x\r\n", g_mac_addr[0], g_mac_addr[1], g_mac_addr[2], g_mac_addr[3], g_mac_addr[4], g_mac_addr[5]);
	
 	g_wifi_init = 1;
    printk("wifi open ok\r\n");
    return 0;
}

static int aic_wifi_close(int mode)
{
    int ret = 0;
    struct rwnx_hw *rwnx_hw = g_rwnx_hw;

    AIC_LOG_DEBUG("aic_wifi_deinit_mode: %d\n", mode);

    if (g_wifi_init == 0)
    {
        AIC_LOG_INFO("aic_wifi_deinit already deinit\r\n");
        return 0;
    }

    if (mode == WIFI_MODE_AP) {
        ret = wlan_stop_ap();
        if (ret) {
            AIC_LOG_ERROR("wlan_stop_ap failed: %d\n", ret);
            return -1;
        } else {
            AIC_LOG_INFO("wlan_stop_ap success: %d\n", ret);
        }
        rwnx_hw->net_id = 0;
    }
    AIC_LOG_DEBUG("aic_wifi_close success\r\n");
    return ret;
}

void aic_wifi_reset(void)
{
	platform_pwr_en_pin_set(1);
	usleep(10);
	platform_pwr_en_pin_set(0);
	usleep(20);
	platform_pwr_en_pin_set(1);
	usleep(10);
}

AIC_WIFI_MODE aic_wifi_get_mode(void)
{
	return dev_mode;
}

void aic_wifi_set_mode(AIC_WIFI_MODE mode)
{
	dev_mode = mode;
}

void aic_wifi_event_register(aic_wifi_event_cb cb)
{
    g_aic_wifi_event_cb = (aic_wifi_event_cb)cb;
}

int wifi_drv_event_set_cbk(wifi_drv_event_cbk cbk)
{
    aw_aic_wifi_event_cb = cbk;
    AIC_LOG_DEBUG("%s is called, aw_aic_wifi_event_cb: %p\r\n", __func__, aw_aic_wifi_event_cb);

    return 1;
}

void wifi_drv_event_reset_cbk(void)
{
    aw_aic_wifi_event_cb = NULL;

    aic_wifi_deinit(WIFI_MODE_AP);
}
static wifi_event_handle m_scan_result_handle = NULL;
static wifi_event_handle m_scan_done_handle = NULL;
static wifi_event_handle m_join_success_handle = NULL;
static wifi_event_handle m_join_fail_handle = NULL;
static wifi_event_handle m_leave_handle = NULL;


static unsigned int aic_p2p_dev_port = 7236; //default port number

enum SM_WIFI_STATE{
    ST_NO_CONNECT,
    ST_CONNECT_IND,
    ST_DHCP_READY,
    ST_DISCONNECT
};

void aic_wifi_event_callback(AIC_WIFI_EVENT enEvent, aic_wifi_event_data *enData)
{
    switch(enEvent)
    {
        case SCAN_RESULT_EVENT:
        {
            if (m_scan_result_handle)
            {
                m_scan_result_handle(enData);
            }
            break;
        }
        case SCAN_DONE_EVENT:
        {
            if (m_scan_done_handle)
            {
                m_scan_done_handle(enData);
            }
            break;
        }
        case JOIN_SUCCESS_EVENT:
        {
            AIC_LOG_DEBUG("JOIN_SUCCESS_EVENT\r\n");
            // test_dhcp(5000);

            // test_dhcp(10000);

            if (m_join_success_handle)
            {
                m_join_success_handle(enData);
            }
            break;
        }
        case JOIN_FAIL_EVENT:
        {
            if (m_join_fail_handle)
            {
                m_join_fail_handle(enData);
            }
            break;
        }
        case LEAVE_RESULT_EVENT:
        {
            if (m_leave_handle)
            {
                m_leave_handle(enData);
            }
            break;
        }
		case PRO_DISC_REQ_EVENT:
        {
            uint32_t *mac_addr = (uint32_t *)enData->data.auth_deauth_data.reserved;
            aic_dbg("PRO_DISC_REQ_EVENT mac_addr = %02x:%02x:%02x:%02x:%02x:%02x\r\n"
                   , mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
            break;
        }
        case EAPOL_STA_FIN_EVENT:
        {
            uint32_t *mac_addr = (uint32_t *)enData->data.auth_deauth_data.reserved;
            AIC_LOG_INFO("EAPOL_STA_FIN_EVENT mac_addr = %02x:%02x:%02x:%02x:%02x:%02x\r\n"
                   , mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
            break;
        }
        case EAPOL_P2P_FIN_EVENT:
        {
            uint32_t *mac_addr = (uint32_t *)enData->data.auth_deauth_data.reserved;
            aic_dbg("EAPOL_P2P_FIN_EVENT mac_addr = %02x:%02x:%02x:%02x:%02x:%02x\r\n"
                   , mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
            break;
        }
        case ASSOC_IND_EVENT:
        {
            uint32_t *mac_addr = (uint32_t *)enData->data.auth_deauth_data.reserved;
            AIC_LOG_INFO("ASSOC_IND_EVENT mac_addr = %02x:%02x:%02x:%02x:%02x:%02x\r\n"
                   , mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
            break;
        }
		case STA_DISCONNECT_EVENT:
        {
            uint32_t *mac_addr = (uint32_t *)enData->data.auth_deauth_data.reserved;
            AIC_LOG_INFO("STA_DISCONNECT_EVENT mac_addr = %02x:%02x:%02x:%02x:%02x:%02x\r\n"
                   , mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
            break;
        }
        case DISASSOC_STA_IND_EVENT:
        {
            uint32_t *mac_addr = (uint32_t *)enData->data.auth_deauth_data.reserved;
            AIC_LOG_INFO("DISASSOC_STA_IND_EVENT mac_addr = %02x:%02x:%02x:%02x:%02x:%02x\r\n"
                   , mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
            break;
        }
		case DISASSOC_P2P_IND_EVENT:
        {
            uint32_t *mac_addr = (uint32_t *)enData->data.auth_deauth_data.reserved;
            int res = 0;
            int fhost_vif_idx = 0;
            #ifdef ENABLE_WPS_PBC
            //优化pbc 激活逻辑，在一台go client 主动关闭连接后重新激活PBC 模式   .by pc.wang 2024/5/28
            res = fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, "WPS_PBC");
            AIC_LOG_INFO("[[wpa]] WPS_PBC: %d\r\n",res);
            #endif

            AIC_LOG_INFO("DISASSOC_P2P_IND_EVENT mac_addr = %02x:%02x:%02x:%02x:%02x:%02x\r\n"
                   , mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
            break;
        }
        case STA_DHCP_SUCCESS_EVENT:
        {
            break;
        }
        default:
            break;
    }
    fsc_wifi_event_cb(enEvent, enData);
}

int user_p2p_setDN(const char* device_name) 
{
	int fhost_vif_idx = 0;
	char set_p2p_dev_name_cmd[64];
	char set_ap_dev_name_cmd[64];
    strcpy(set_p2p_dev_name_cmd, "SET p2p_dev_name ");
	strcpy(set_ap_dev_name_cmd, "P2P_SET ssid_postfix ");
    strcat(set_p2p_dev_name_cmd, device_name);
	strcat(set_ap_dev_name_cmd, device_name);
	fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, set_p2p_dev_name_cmd);
	fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, set_ap_dev_name_cmd);
    return 0;
}

int user_autodefine_p2p_setDN(const char* device_name,const char* ap_name) 
{
	int fhost_vif_idx = 0;
    int ret = 0;
	char set_p2p_dev_name_cmd[64];
	char set_ap_dev_name_cmd[64];
    strcpy(set_p2p_dev_name_cmd, "SET p2p_dev_name ");
	strcpy(set_ap_dev_name_cmd, "P2P_SET ssid_postfix ");
    strcat(set_p2p_dev_name_cmd, device_name);
	strcat(set_ap_dev_name_cmd, ap_name);
	ret = fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, set_p2p_dev_name_cmd);
    if(ret) {
        AIC_LOG_INFO("fhost_wpa_execute_cmd: %s failed.\n", set_p2p_dev_name_cmd);
        assert(0);
    }

	ret = fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, set_ap_dev_name_cmd);
    if(ret) {
        AIC_LOG_INFO("fhost_wpa_execute_cmd: %s failed.\n", set_ap_dev_name_cmd);
        assert(0);
    }
    return 0;
}

int user_set_wfd_type(int wfd_device_type) 
{
	int fhost_vif_idx = 0;
        int ret = 0;
	if (wfd_device_type){
	    ret = fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, "WFD_SUBELEM_SET 0 000600111C440032");
        assert(ret == 0);
    }
	else{ 
	    ret = fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, "WFD_SUBELEM_SET 0 000600101C440032");
        assert(ret == 0);
    }
    return 0;
}

int user_set_wfd_enable(int wfd_device_enable) 
{
	int fhost_vif_idx = 0;
        int ret = 0;
	if (wfd_device_enable){
		ret = fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, "SET wifi_display 1");
        assert(ret == 0);
    }
	else {
		ret = fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, "SET wifi_display 0");
        assert(ret == 0);
    }
    return 0;
}

#if 0
int user_wps_button_pushed(void)
{
    int fhost_vif_idx = 0;
    AIC_LOG_INFO("%s in\n", __func__);
    fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, "WPS_PBC");
    return 0;
}
#endif

//old  version
#if 0
int user_p2p_start(int cmd_flag)
{
    struct aic_p2p_cfg user_p2p_cfg;
    aic_get_p2p_param(&user_p2p_cfg);

	if (!p2p_started) {
		g_rwnx_hw->net_id = wlan_start_p2p(&user_p2p_cfg);
	}

    user_autodefine_p2p_setDN(user_p2p_cfg.aic_p2p_ssid.array,user_p2p_cfg.aic_ap_ssid.array);
    vTaskDelay(200);

	if (cmd_flag) {
#if 1
		char set_p2p_go_cmd[128];
		char freq[5];
        uint16_t prim20_freq;
		int fhost_vif_idx = 0;
		
		memset(set_p2p_go_cmd, 0, sizeof(set_p2p_go_cmd));
    	strcpy(set_p2p_go_cmd, "P2P_GROUP_ADD he ");
		if(strlen(user_p2p_cfg.aic_ap_passwd.array))
		{
			strcat(set_p2p_go_cmd, "pass=");
			strcat(set_p2p_go_cmd, user_p2p_cfg.aic_ap_passwd.array);
		}
		strcat(set_p2p_go_cmd, " freq=");

		memset(freq, 0, sizeof(freq));
		if ((user_p2p_cfg.band == 0) && (user_p2p_cfg.channel == 0)) {
        	prim20_freq = phy_channel_to_freq(PHY_BAND_2G4, 11);
    	} else {
        	prim20_freq = phy_channel_to_freq(user_p2p_cfg.band, user_p2p_cfg.channel);
    	}
        memset(freq, 0, sizeof(freq));
		sprintf(freq, "%d", prim20_freq);
    	strcat(set_p2p_go_cmd, freq);
		
		if (strlen(set_p2p_go_cmd) >= sizeof(set_p2p_go_cmd)) {
            AIC_LOG_INFO("Cmd truncated. need %d bytes\n", strlen(set_p2p_go_cmd));
    	}
		AIC_LOG_INFO("set_p2p_go_cmd as %s\n", set_p2p_go_cmd);
		user_set_wfd_type(1);
		user_set_wfd_enable(1);
		//fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, "WFD_SUBELEM_SET 0 000600111C440032");

		int res = fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, -1, set_p2p_go_cmd);
		AIC_LOG_INFO("[[wpa]] add group:%d\r\n",res);
		
		res = fhost_wpa_enable_network(fhost_vif_idx, 20000);
		AIC_LOG_INFO("[[wpa]] fhost_wpa_enable_network:%d\r\n",res);
		
		res = fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, "WPS_PBC");
#else
		user_p2p_setDN("AIC_P2P_TEST");
#endif
        // user_autodefine_p2p_setDN(user_p2p_cfg.aic_p2p_ssid.array,"my_ap");
		
	}else {
		AIC_LOG_INFO("No need to start p2p go for now\n");
	}
	aic_wifi_set_mode(WIFI_MODE_P2P);
	user_set_wfd_type(1);
	return g_rwnx_hw->net_id;
}
#endif

int user_p2p_start(int cmd_flag)
{
    struct aic_p2p_cfg user_p2p_cfg;
    aic_get_p2p_param(&user_p2p_cfg);
    int res = 0;

	if (!p2p_started) {
		g_rwnx_hw->net_id = wlan_start_p2p(&user_p2p_cfg);
        aic_wifi_set_mode(WIFI_MODE_P2P);
	}

    user_autodefine_p2p_setDN(user_p2p_cfg.aic_p2p_ssid.array,user_p2p_cfg.aic_ap_ssid.array);
    vTaskDelay(200);

	if (cmd_flag) {
#if 1
		char set_p2p_go_cmd[128];
		char freq[5];
        uint16_t prim20_freq;
		int fhost_vif_idx = 0;
		
		memset(set_p2p_go_cmd, 0, sizeof(set_p2p_go_cmd));

        strcpy(set_p2p_go_cmd, "P2P_GROUP_ADD he  persistent persistent_reconnect=1 ");
    	//strcpy(set_p2p_go_cmd, "P2P_GROUP_ADD he  ");//added by @pc.wang 2024/6/12
		if(strlen(user_p2p_cfg.aic_ap_passwd.array))
		{
			strcat(set_p2p_go_cmd, " pass=");
			strcat(set_p2p_go_cmd, user_p2p_cfg.aic_ap_passwd.array);
		}
		strcat(set_p2p_go_cmd, " freq=");

		memset(freq, 0, sizeof(freq));
		if ((user_p2p_cfg.band == 0) && (user_p2p_cfg.channel == 0)) {
        	prim20_freq = phy_channel_to_freq(PHY_BAND_2G4, 11);
    	} else {
        	prim20_freq = phy_channel_to_freq(user_p2p_cfg.band, user_p2p_cfg.channel);
    	}
        memset(freq, 0, sizeof(freq));
		sprintf(freq, "%d", prim20_freq);
    	strcat(set_p2p_go_cmd, freq);
		
		if (strlen(set_p2p_go_cmd) >= sizeof(set_p2p_go_cmd)) {
            AIC_LOG_INFO("Cmd truncated. need %d bytes\n", strlen(set_p2p_go_cmd));
    	}
		AIC_LOG_INFO("set_p2p_go_cmd as %s\n", set_p2p_go_cmd);
		user_set_wfd_type(1);
		user_set_wfd_enable(1);
		//fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, "WFD_SUBELEM_SET 0 000600111C440032");

		res = fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, -1, set_p2p_go_cmd);
		AIC_LOG_INFO("[[wpa]] add group:%d\r\n",res);
		
		res = fhost_wpa_enable_network(fhost_vif_idx, 20000);
		AIC_LOG_INFO("[[wpa]] fhost_wpa_enable_network:%d\r\n",res);
		
        #ifdef ENABLE_WPS_PBC
		res = fhost_wpa_execute_cmd(fhost_vif_idx, NULL, NULL, 300, "WPS_PBC");
        AIC_LOG_INFO("[[wpa]] WPS_PBC: %d\r\n",res);
        #endif
#else
		user_p2p_setDN("AIC_P2P_TEST");
#endif
        // user_autodefine_p2p_setDN(user_p2p_cfg.aic_p2p_ssid.array,"my_ap");
		
	}else {
		AIC_LOG_INFO("No need to start p2p go for now\n");
	}
	//aic_wifi_set_mode(WIFI_MODE_P2P);
	//user_set_wfd_type(1);
	return g_rwnx_hw->net_id;
}


int aic_wlan_start_sta(struct aic_sta_cfg *sta_cfg)
{
    static uint8_t sta_started = 0;
    int ret = -1;
    if(!g_wifi_init)
        return ret;
    // test_main_entry();
    if(!sta_started)
    {
        sta_started = 1;
        wlan_start_sta(sta_cfg->aic_ap_ssid.array, sta_cfg->aic_ap_passwd.array, -1);
    }
    else
    {
        wlan_disconnect_sta(0);
        wlan_start_sta(sta_cfg->aic_ap_ssid.array, sta_cfg->aic_ap_passwd.array, -1);
    }

#if DEBUG
    AIC_LOG_INFO("cfg sta ssid:%s,pw:%s\r\n",sta_cfg->aic_ap_ssid.array,sta_cfg->aic_ap_passwd.array);
    AIC_LOG_INFO("ssid len:%d,password len:%d\r\n",sta_cfg->aic_ap_ssid.length,sta_cfg->aic_ap_passwd.length);
#endif 

    ret =  wlan_sta_connect(sta_cfg->aic_ap_ssid.array, sta_cfg->aic_ap_passwd.array, sta_cfg->timeout_ms);
    if(ret == AIC_SUCCESS){
        strncpy(remote_ap_ssid.array, sta_cfg->aic_ap_ssid.array, sta_cfg->aic_ap_ssid.length);
        remote_ap_ssid.length = sta_cfg->aic_ap_ssid.length;
        remote_ap_ssid.array[remote_ap_ssid.length] = '\0';
    }else {
        remote_ap_ssid.length = 0;
        remote_ap_ssid.array[0] = '\0';
    }

    return ret;
}

int aic_wlan_sta_get_ip(unsigned int *ip, unsigned int *mask, unsigned int *gw)
{
    int ret = net_if_get_ip((net_if_t *)fhost_to_net_if(0), (uint32_t *)ip, (uint32_t *)mask, (uint32_t *)gw);
    return ret;
}

void aic_wlan_set_default_ap_cfg(struct aic_ap_cfg *ap_cfg)
{
#define AP_SSID_STRING  "SXW_AP_FSC"
#define AP_PASS_STRING  "12345678"
    memset(ap_cfg,0,sizeof(struct aic_ap_cfg));
    //set 
    struct aic_ap_cfg default_ap_cfg = {
        .aic_ap_ssid = {
            strlen(AP_SSID_STRING),
            AP_SSID_STRING
        },
        #if 1
        .aic_ap_passwd = {
            strlen(AP_PASS_STRING),
            AP_PASS_STRING
        },
        #else //for test. no password ,no encryption @martin.
        .aic_ap_passwd = {
            0,
            ""
        },
        #endif 
        .band = 1,
        .type = PHY_CHNL_BW_20,
        .channel = 36,
        .hidden_ssid = 0,
        .max_inactivity = 60,
        .enable_he = 1,
        .enable_acs = 0,
        .bcn_interval = 100,
        .sta_num = 10,
        .sercurity_type = KEY_WPA2
    };
    memcpy(ap_cfg,&default_ap_cfg,sizeof(struct aic_ap_cfg));
#undef AP_SSID_STRING
#undef AP_PASS_STRING
}

int aic_wlan_start_default_ap(void)
{
    struct aic_ap_cfg ap_cfg;
    aic_wlan_set_default_ap_cfg(&ap_cfg);

    return aic_wlan_start_ap(&ap_cfg);
}

int aic_wlan_start_ap(struct aic_ap_cfg *ap_cfg)
{
    int ret = -1;

    if(!g_wifi_init)
        return ret;
    aic_wifi_set_mode(WIFI_MODE_AP);
    wlan_stop_ap();

    g_rwnx_hw->net_id = wlan_start_ap(ap_cfg);
    if(g_rwnx_hw->net_id == 0)
    {
        fsc_wifi_event_cb(FSC_EVENT_AP_START, NULL);
    } else {
        fsc_err("net_id is not 0.\n");
    }
#if PLATFORM_SUPPORT_RTTHREAD
    
#else
    ip_addr_t ipaddr;
    ip_addr_t netmask;
    ip_addr_t gw;
    IP4_ADDR(&ipaddr, GW_ADDR0, GW_ADDR1, GW_ADDR2, GW_ADDR3);
    IP4_ADDR(&netmask, NETMASK_ADDR0, NETMASK_ADDR1 , NETMASK_ADDR2, NETMASK_ADDR3);
    IP4_ADDR(&gw, GW_ADDR0, GW_ADDR1, GW_ADDR2, GW_ADDR3);		
    net_if_up((struct netif*)fhost_to_net_if(0));
    netif_set_addr((struct netif*)fhost_to_net_if(0), &ipaddr, &netmask, &gw);	
    net_if_t *netif = (net_if_t*)fhost_to_net_if(0);
    netif_set_default(netif);
    dhcpd_start(netif->name);
#endif
    
    return 0;
}


void aic_config_p2p_param(const char *dev_name, const char *ssid, const char *passwd)
{
    memset(&pre_p2p_cfg,0,sizeof(struct aic_p2p_cfg));
    pre_p2p_cfg.aic_p2p_ssid.length = (strlen(dev_name) > AIC_MAX_SSID_LEN-1)?(AIC_MAX_SSID_LEN -1):strlen(dev_name);
    memcpy(&pre_p2p_cfg.aic_p2p_ssid.array,dev_name,pre_p2p_cfg.aic_p2p_ssid.length);
    pre_p2p_cfg.aic_ap_ssid.length = (strlen(ssid) > AIC_MAX_SSID_LEN-1)?(AIC_MAX_SSID_LEN -1):strlen(ssid);
    memcpy(&pre_p2p_cfg.aic_ap_ssid.array,ssid,pre_p2p_cfg.aic_ap_ssid.length);
    pre_p2p_cfg.aic_ap_passwd.length = (strlen(passwd) > AIC_MAX_PASSWD_LEN-1)?(AIC_MAX_PASSWD_LEN -1):strlen(passwd);
    memcpy(&pre_p2p_cfg.aic_ap_passwd.array,passwd,pre_p2p_cfg.aic_ap_passwd.length);

    #if 1                   //2.4G test
    pre_p2p_cfg.band = 0;
    pre_p2p_cfg.type = PHY_CHNL_BW_20;
    pre_p2p_cfg.channel = 11;
    pre_p2p_cfg.enable_he = 1;
    pre_p2p_cfg.enable_acs = 0;
    #else                   //5G test
    pre_p2p_cfg.band = 1;
    pre_p2p_cfg.type = PHY_CHNL_BW_40;
    pre_p2p_cfg.channel = 48;
    pre_p2p_cfg.enable_he = 1;
    pre_p2p_cfg.enable_acs = 0;
    #endif
}

int8_t aic_get_rssi(void)
{
    return ap_rssi;
}

int16_t aic_get_channel(void)
{
    return ap_channel;
}
struct mac_addr *aic_get_bssid(void)
{
    return &ap_bssid;
}

struct ap_ssid  *aic_get_ssid(void)
{
    return &remote_ap_ssid;
}

int aic_get_p2p_param(struct aic_p2p_cfg *local_p2p_cfg)
{
    if(!local_p2p_cfg) return 0;
    memcpy(local_p2p_cfg,&pre_p2p_cfg,sizeof(struct aic_p2p_cfg));
    return 1;
}


void aic_p2p_set_addr(ip4_addr_t *ip,ip4_addr_t *mask,ip4_addr_t *gw)
{
    net_if_t *netif = (net_if_t*)fhost_to_net_if(0);
    net_if_up(netif);
    netif_set_addr(netif, ip, mask, gw);
    netif_set_default(netif);//@pc.wang
    //mdns_start(netif);  
    dhcpd_start(netif->name);
}

int aic_wlan_start_p2p(const char *dev_name, const char *ssid, const char *passwd)
{
    int ret = -1;
    if(!g_wifi_init)
        return ret;

    AIC_LOG_INFO("aic_wlan_start_p2p:  dev_name: %s  ssid: %s  passwd: %s\n", dev_name?dev_name:"null", 
                                 ssid?ssid:"null", passwd?passwd:"null");
    // dhcps_init();
    aic_wifi_set_mode(WIFI_MODE_P2P);
    aic_config_p2p_param(dev_name,ssid,passwd);
    g_rwnx_hw->net_id = user_p2p_start(1);//user_p2p_start(0);
#if PLATFORM_SUPPORT_RTTHREAD
    //do nothing.
#else
    ip_addr_t ipaddr;
    ip_addr_t netmask;
    ip_addr_t gw;
    IP4_ADDR(&ipaddr, GW_ADDR0, GW_ADDR1, GW_ADDR2, GW_ADDR3);
    IP4_ADDR(&netmask, NETMASK_ADDR0, NETMASK_ADDR1 , NETMASK_ADDR2, NETMASK_ADDR3);
    IP4_ADDR(&gw, GW_ADDR0, GW_ADDR1, GW_ADDR2, GW_ADDR3);		
    net_if_up((struct netif*)fhost_to_net_if(0));
    netif_set_addr((struct netif*)fhost_to_net_if(0), &ipaddr, &netmask, &gw);	
    net_if_t *netif = (net_if_t*)fhost_to_net_if(0);
    netif_set_default(netif);
    dhcpd_start(netif->name);
#endif 


    return 0;
}

int aic_wifi_init(int mode)
{
    int ret;
    
    AIC_LOG_INFO("aic_wifi_init, mode=%d\r\n", mode);
    AIC_LOG_DEBUG("release version:%s\r\n", AICWF_RELEASE_VERSION);

    if (g_wifi_init == 1)
    {
        AIC_LOG_INFO("aic_wifi_init already init\r\n");
        return g_rwnx_hw->net_id;
    }
    
    ret = aic_wifi_open(mode);
    if (ret) 
    {
        AIC_LOG_ERROR("wifi_open fail, ret=%d\n", ret);
        return -1;
    }

	set_mac_address(g_mac_addr);

    aic_wifi_event_register(aic_wifi_event_callback);
    
    AIC_LOG_DEBUG("aic_wifi_init ok\r\n");
    
    return g_rwnx_hw->net_id;
}

int aic_wifi_inited(void)
{
    return g_wifi_init;
}

void aic_wifi_deinit(int mode)
{
    AIC_LOG_INFO("aic_wifi_deinit, mode=%d\r\n", mode);

    if (g_wifi_init == 1)
    {
       aic_wifi_close(mode);

       aic_wifi_event_register(NULL);
    }

    g_wifi_init = 0;

    AIC_LOG_INFO("aic_wifi_deinit ok\r\n");
}



int wpa_sta_connect(const char *ssid, const char *passwd, int timeout_ms)
{
    struct aic_sta_cfg sta_cfg;
    int len = 0;

    len = strlen(ssid);
    strncpy(sta_cfg.aic_ap_ssid.array, ssid, len);
    sta_cfg.aic_ap_ssid.array[len] = '\0';
    sta_cfg.aic_ap_ssid.length = len;

    len = strlen(passwd);
    strncpy(sta_cfg.aic_ap_passwd.array, passwd, len);
    sta_cfg.aic_ap_passwd.array[len] = '\0';
    sta_cfg.aic_ap_passwd.length = len;

    sta_cfg.timeout_ms = timeout_ms;
      
    return aic_wlan_start_sta(&sta_cfg);
}

int aic_wifi_switch(int mode)
{
    //to do 
    AIC_LOG_DEBUG("aic_wifi_switch ...\n");
    aic_wifi_deinit(current_mode);
    wifi_on(mode);
    
    return 0;
}

int wpa_sta_disconnect(void)
{
    aic_wifi_deinit(current_mode);
    AIC_LOG_DEBUG("wpa_sta_disconnect ...\n");
    return 0;
}

void lwip_set_loop_net_if(struct netif *net_if)
{
    fhost_set_net_if(0, net_if);
    fsc_dbg("<-*->\n");
}

int wifi_on(AIC_WIFI_MODE mode)
{
    int ret = 1;
	int timeout = 20;

    if(g_wifi_init) {
		AIC_LOG_INFO("WIFI is already running.\n");
        return AIC_SUCCESS;
	}

    while(!g_freertos_init){
        usleep(100000);
        AIC_LOG_INFO("...");
    }
    AIC_LOG_INFO("\n");

    current_mode = mode;
	aic_wifi_set_mode(mode);
	ret = aic_wifi_init(mode);
	if(ret == 0)
	{
	    switch (mode) {
            case WIFI_MODE_STA:
//                wlan_start_sta();
                break;
            case WIFI_MODE_AP:
            {
                struct aic_ap_cfg ap_cfg;
                aic_wlan_set_default_ap_cfg(&ap_cfg);
                g_rwnx_hw->net_id = wlan_start_ap(&ap_cfg);
                if(g_rwnx_hw->net_id == 0)
                {
                    fsc_wifi_event_cb(FSC_EVENT_AP_START, NULL);
                } else {
                    fsc_err("net_id is not 0.\n");
                }
            }break;
            case WIFI_MODE_P2P:
//                wlan_start_p2p();
                break;
            default:
                break;
        }

	}
    AIC_LOG_INFO("[AIC]wifi_on : %s mode\n", (mode == WIFI_MODE_STA ? "STA": (mode == WIFI_MODE_AP ? "AP": (mode == WIFI_MODE_P2P ? "P2P" : "else"))));

    return ret;
}

int wifi_off(void)
{
    aic_wifi_deinit(current_mode);
    AIC_LOG_INFO("wifi is [OFF]\n");
    return 0;
}

