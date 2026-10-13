#include <linux/defs.h>
#include <linux/types.h>
#include "wpas_hapd.h"
#include "wpas_hapd_parse.h"

#ifndef hgic_dbg
#define hgic_dbg(fmt, ...) PRINTF("%s:%d::"fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#endif

#ifndef hgic_err
#define hgic_err(fmt, ...) PRINTF("%s:%d::"fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#endif

//#define REPLY_BUFF_SIZE (4096)
//#define AP_INFO_BUFF_SIZE (2048 * 10)
//#define MAX_STA_COUNT 32//(AP_INFO_BUFF_SIZE / 200)
//#define STR_CUTDOWN_BUFFER_LEN  (1024)
#ifndef MAC2STR
#define MAC2STR(a) (a)[0]&0xff, (a)[1]&0xff, (a)[2]&0xff, (a)[3]&0xff, (a)[4]&0xff, (a)[5]&0xff
#define MACSTR "%02x:%02x:%02x:%02x:%02x:%02x"
#define COMPACT_MACSTR "%02x%02x%02x%02x%02x%02x"
#endif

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

char *hgics_strchr(char *str, char s, int index)
{
    int i = 0;

    while (*str && i != index) {
        if (*str == s) {
            i++;
        }
        str++;
    }

    return (i && i == index) ? str : NULL;
}

void str2mac(char *dst, char *src)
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

int hgic_ch2freq(int chan)
{
	if (chan >= 1 && chan <= 14) {
		if (chan == 14)
			return 2484;
		else if (chan < 14)
			return 2407 + chan * 5;
	} else if (chan >= 36 && chan <= 177)
		return 5000 + chan * 5;

	return 0; /* not supported */
}

int hgic_freq2ch(int freq)
{
	if (freq == 2484)
		return 14;
	else if (freq < 2484)
		return (freq - 2407) / 5;
	else if (freq >= 4910 && freq <= 4980)
		return (freq - 4000) / 5;
	else if (freq <= 45000) /* DMG band lower limit */
		return (freq - 5000) / 5;
	else if (freq >= 58320 && freq <= 64800)
		return (freq - 56160) / 2160;
	else
		return 0;
}


static void hgic_print_hex(char *buf, int len)
{
    int i = 0;

    for (i = 0; i < len; i++) {
        if (i > 0 && i % 16 == 0) { PRINTF("\r\n"); }
        else if (i > 0 && i % 8 == 0) { PRINTF("  "); }
        PRINTF("%02x ", buf[i] & 0xff);
    }
    PRINTF("\r\n\r\n");
}

/*

bssid=5c:de:34:79:4e:35
freq=2452
ssid=akoswpa2
id=0
mode=station
wifi_generation=4
pairwise_cipher=CCMP
group_cipher=CCMP
key_mgmt=WPA2-PSK
wpa_state=COMPLETED
ip_address=$PO
address=d8:83:32:c1:0c:58
*/

int hgic_parse_wifi_state(const char *buff,struct wlan_info *info)
{
    char *pdata   = NULL;
    char *elem_buf = NULL;
    char *ptemp = NULL;
    
    if(buff == NULL || info == NULL || strlen(buff) == 0) {
        hgic_err("Input param error!\n");
        return -1;
    }
    
    elem_buf = MALLOC(STR_CUTDOWN_BUFFER_LEN); 
    if(elem_buf == NULL) {
        hgic_err("Error,no memory!\n");
        return -1;
    } 
    memset(elem_buf,0,STR_CUTDOWN_BUFFER_LEN);
    memset(info,0,sizeof(struct wlan_info));
    
    pdata = strstr(buff, "bssid=");
    if(pdata) {
        hgics_str_cutdown(pdata, '\n', elem_buf, STR_CUTDOWN_BUFFER_LEN);
        if(strlen(elem_buf)){
            str2mac(info->bssid, elem_buf + 6);
            hgic_dbg("bssid:"MACSTR"\n",MAC2STR(info->bssid));//format:bssid=AP_MAC            
        }
    } 

    pdata = strstr(buff,"freq=");
    if(pdata){
        hgics_str_cutdown(pdata, '\n', elem_buf, STR_CUTDOWN_BUFFER_LEN); 
        if(strlen(elem_buf)){
            info->channel = atoi(elem_buf+5);//format:freq=2412...
            hgic_dbg("channel:%d\n",info->channel);
        }
    }
    
    ptemp = pdata;
    if(ptemp) {
        pdata = strstr(ptemp ,"ssid=");
        if(pdata) {
            hgics_str_cutdown(pdata, '\n', elem_buf, STR_CUTDOWN_BUFFER_LEN);
            if(strlen(elem_buf)){
                strncpy(info->ssid, elem_buf + 5,
                    strlen(elem_buf + 5) > sizeof(info->ssid) ? 
                    sizeof(info->ssid) : strlen(elem_buf + 5));
                hgic_dbg("ssid:%s\n",info->ssid);
            }
        }        
    }

    ptemp = pdata;    
    if(ptemp) {
        pdata = strstr(ptemp ,"id=");
        if(pdata) {
            hgics_str_cutdown(pdata, '\n', elem_buf, STR_CUTDOWN_BUFFER_LEN);
            if(strlen(elem_buf)){
                info->id = atoi(elem_buf+3);//format:id=0...
                hgic_dbg("id:%d\n",info->id);
            }
        }        
    }

    ptemp = pdata;
    if(ptemp) {
        pdata = strstr(ptemp ,"mode=");
        if(pdata) {
            hgics_str_cutdown(pdata, '\n', elem_buf, STR_CUTDOWN_BUFFER_LEN);
            if(strlen(elem_buf)){
                strncpy(info->mode, elem_buf + 5,
                    strlen(elem_buf + 5) > sizeof(info->mode) ? 
                    sizeof(info->mode) : strlen(elem_buf + 5));
                hgic_dbg("wifi mode:%s\n",info->mode);
            }
        }        
    }

    ptemp = pdata;
    if(ptemp) {
        pdata = strstr(ptemp ,"wifi_generation=");
        if(pdata) {
            hgics_str_cutdown(pdata, '\n', elem_buf, STR_CUTDOWN_BUFFER_LEN);
            if(strlen(elem_buf)){
                info->wifi_generation = atoi(elem_buf+16);//format:id=0...
                hgic_dbg("wifi_generation:%d\n",info->wifi_generation);
            }
        }        
    }

    ptemp = pdata;
    if(ptemp) {
        pdata = strstr(ptemp ,"pairwise_cipher=");
        if(pdata) {
            hgics_str_cutdown(pdata, '\n', elem_buf, STR_CUTDOWN_BUFFER_LEN);
            if(strlen(elem_buf)){
                strncpy(info->cipher, elem_buf + 16,
                    strlen(elem_buf + 16) > sizeof(info->cipher) ? 
                    sizeof(info->cipher) : strlen(elem_buf + 16));
                hgic_dbg("wifi pairwise_cipher:%s\n",info->cipher);
            }
        }        
    }

    ptemp = pdata;
    if(ptemp) {
        pdata = strstr(ptemp ,"key_mgmt=");
        if(pdata) {
            hgics_str_cutdown(pdata, '\n', elem_buf, STR_CUTDOWN_BUFFER_LEN);
            if(strlen(elem_buf)){
                strncpy(info->mgmt, elem_buf + 9,
                    strlen(elem_buf + 9) > sizeof(info->mgmt) ? 
                    sizeof(info->mgmt) : strlen(elem_buf + 9));
                hgic_dbg("wifi key_mgmt:%s\n",info->mgmt);
            }
        }        
    }

    ptemp = pdata;
    if(ptemp) {
        pdata = strstr(ptemp ,"wpa_state=");
        if(pdata) {
            hgics_str_cutdown(pdata, '\n', elem_buf, STR_CUTDOWN_BUFFER_LEN);
            if(strlen(elem_buf)){
                strncpy(info->wpa_state, elem_buf + 10,
                    strlen(elem_buf + 10) > sizeof(info->wpa_state) ? 
                    sizeof(info->wpa_state) : strlen(elem_buf + 10));
                hgic_dbg("wifi wpa_state:%s\n",info->wpa_state);
            }
        }        
    }

    ptemp = pdata;
    if(ptemp) {
        pdata = strstr(ptemp ,"ip_address=");
        if(pdata) {
            hgics_str_cutdown(pdata, '\n', elem_buf, STR_CUTDOWN_BUFFER_LEN);            
            if(strlen(elem_buf)){
                strncpy(info->ip_addr, elem_buf + 11,
                    strlen(elem_buf + 11) > sizeof(info->ip_addr) ? 
                    sizeof(info->ip_addr) : strlen(elem_buf + 1));
                hgic_dbg("wifi ip_addr:%s\n",info->ip_addr);
            }
        }        
    }

    ptemp = pdata + strlen(elem_buf);
    if(ptemp) {
        pdata = strstr(ptemp ,"address=");
        hgics_str_cutdown(pdata, '\n', elem_buf, STR_CUTDOWN_BUFFER_LEN);
        if(strlen(elem_buf)){
            str2mac(info->mac_addr, elem_buf + 8);
            hgic_dbg("macaddr:"MACSTR"\n",MAC2STR(info->mac_addr));//format:bssid=AP_MAC            
        }
    } 
  
    FREE(elem_buf);
    return 0;
}

unsigned int hgic_parse_auth_mode(unsigned char *data)
{
    unsigned int mode = 0;
    if(strstr(data, "SAE")) {
        if(strstr(data,"WPA2")) {
            mode = HUGEIC_KEY_MAX;
        } else {
            mode = HUGEIC_KEY_SAE;
        } 
    } else if(strstr(data,"WPA2")) {
        if(strstr(data,"WPA")) {
            mode = HUGEIC_KEY_MIX;
        } else {
            mode = HUGEIC_KEY_WPA2;
        }         
    } else if(strstr(data,"WPA")) {
        mode = HUGEIC_KEY_WPA;
    } else {
        mode = HUGEIC_KEY_NONE;
    }
    return mode;
}

               
int hgic_parse_scan_info(char *ifname,const char *buff,struct hgic_scan_result *result) 
{
    unsigned char *token = NULL;
    char *ssid    = NULL;
    char *signal  = NULL;
    char bssid[64] = {0};
    int *freq   = 0;
    char *mgmt = NULL;
    char keymgmt[512] = {0};
    int rssi = 0;
    int frequency = 0;
    unsigned int ap_num;
    unsigned int i = 0;
    unsigned int mode = 0;
    
    if(result == NULL) {
        printf("%s,%d:Input param error!\n",__FUNCTION__,__LINE__);
        return -1;
    }
    
    memset(result,0,sizeof(struct hgic_scan_result));
    token = strtok(buff, "\n");   
    token = strtok(NULL, "\n");
    
    while (token != NULL) {
        memset(&bssid,0,sizeof(bssid));
        hgics_str_cutdown(token, '\t', &bssid, sizeof(bssid));
        
        freq   = hgics_strchr(token, '\t', 1);
        signal = hgics_strchr(freq, '\t', 1);
        mgmt   = hgics_strchr(signal, '\t', 1);
        ssid   = hgics_strchr(mgmt, '\t', 1);
        
        rssi = atoi(signal);
        frequency = atoi(freq);
        memset(&keymgmt,0,sizeof(keymgmt));
        hgics_str_cutdown(mgmt, '\t', &keymgmt, sizeof(keymgmt));
        
        //copy to sdk ap_info
        memset(&result->ap_info[i],0,sizeof(struct hgic_ap_info));
        str2mac(&result->ap_info[i].bssid, &bssid);//bssid
        result->ap_info[i].signal       = rssi;
        result->ap_info[i].is_encrypt   = strncmp(keymgmt, "[ESS]", 5) ? 1 : 0;
        result->ap_info[i].network_type = 1;
        result->ap_info[i].freq         = frequency;
        if(strlen(ssid)) {

        printf_decode(result->ap_info[i].ssid, sizeof(result->ap_info[i].ssid), ssid);
        //    strncpy(result->ap_info[i].ssid,ssid,
        //        strlen(ssid) > result->ap_info[i].ssid ? result->ap_info[i].ssid : strlen(ssid));            
        } else {
            strcpy(result->ap_info[i].ssid,"noname");
        }
        
        result->ap_info[i].auth_mode = hgic_parse_auth_mode(mgmt);
        strncpy(result->ap_info[i].encrypt_type, keymgmt,
            strlen(keymgmt) > sizeof(result->ap_info[i].encrypt_type)? 
            result->ap_info[i].encrypt_type : strlen(keymgmt));
        result->ap_total_num++;
        token = strtok(NULL, "\n");
        //hgic_dbg("Parse result:ssid:%s,freq:%d,encrypt:%s,index:%d\n",result->ap_info[i].ssid,
        //    result->ap_info[i].freq,result->ap_info[i].encrypt_type,i);
        i++;
    }
    //FREE(buff);
    hgic_dbg("Leave!\n");
    return 0;
}

int hgics_str_cutdown(char *str,char s,char *output,unsigned int buff_len)
{
    char *buff = NULL;
    char *ptr  = NULL;
    
    if(str == NULL) {
        hgic_dbg("Input param error!\n");
        return -1;
    }
    if(strlen(str) == 0 || strlen(str) > STR_CUTDOWN_BUFFER_LEN) {
        hgic_dbg("String too long,plz small than %d\n",STR_CUTDOWN_BUFFER_LEN);
        return -1;
    }
    
    buff = MALLOC(STR_CUTDOWN_BUFFER_LEN);
    if(buff == NULL) {
        hgic_dbg("Input param error!\n");
        return -1;
    }
    memset(buff,0,STR_CUTDOWN_BUFFER_LEN);
    ptr = buff;
    while(*str) {
        if(*str == s) {
            break;
        }
        *ptr = *str;
        ptr++;
        str++;
    }
    
    if(output) {
        memset(output,0,buff_len);
        memcpy(output,buff,buff_len > strlen(buff) ? strlen(buff) : buff_len);
    }
    FREE(buff);
    return 0;
}


