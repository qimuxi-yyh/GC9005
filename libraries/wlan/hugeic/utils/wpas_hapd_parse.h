#ifndef _HGIC_WPAS_HAPD_PARSE_H_
#define _HGIC_WPAS_HAPD_PARSE_H_

#define REPLY_BUFF_SIZE (4096)
#define AP_INFO_BUFF_SIZE (2048 * 10)
#define MAX_STA_COUNT 64//(AP_INFO_BUFF_SIZE / 200)
#define STR_CUTDOWN_BUFFER_LEN  (1024)
#ifndef MAC2STR
#define MAC2STR(a) (a)[0]&0xff, (a)[1]&0xff, (a)[2]&0xff, (a)[3]&0xff, (a)[4]&0xff, (a)[5]&0xff
#define MACSTR "%02x:%02x:%02x:%02x:%02x:%02x"
#define COMPACT_MACSTR "%02x%02x%02x%02x%02x%02x"
#endif

typedef enum {
    HUGEIC_KEY_NONE = 0,
    HUGEIC_KEY_WEP,
    HUGEIC_KEY_WEP_SHARE,
    HUGEIC_KEY_WPA,
    HUGEIC_KEY_WPA2,
    HUGEIC_KEY_MIX,
    HUGEIC_KEY_SAE,
    HUGEIC_KEY_SAE_COMPIT,
    HUGEIC_KEY_MAX,
} ENCRYPT_TYPE;

typedef struct hgic_ap_info {
    char ssid[33];
    unsigned char network_type;
    unsigned char is_encrypt;
    char signal;
    unsigned char auth_mode;
    unsigned char encrypt_type[64];
    unsigned char bssid[6];
    unsigned int  freq;
};

struct hgic_scan_result {
    int ap_total_num;
    struct hgic_ap_info ap_info[MAX_STA_COUNT];
};

struct wlan_info {
    char bssid [6];
    char ssid  [32];
    char mode  [32];
    char cipher[32];
    char mgmt  [32];
    char ip_addr[32];
    char wpa_state [32];
    char mac_addr[6];
    int channel;  
    int id;
    int wifi_generation;
};

void str2mac(char *dst, char *src);
int hgic_ch2freq(int chan);
int hgic_freq2ch(int freq);
unsigned int hgic_parse_auth_mode(unsigned char *data);
int hgic_parse_scan_info(char *ifname,const char *buff,struct hgic_scan_result *result); 
int hgics_str_cutdown(char *str,char s,char *output,unsigned int buff_len);
int hgic_parse_wifi_state(const char *buff,struct wlan_info *info);

#endif

