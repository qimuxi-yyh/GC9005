/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-11-21     huyt       the first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include "drv_common.h"
#include "stdbool.h"

#define DBG_TAG     "EY"
#define DBG_LVL     DBG_INFO
#include <rtdbg.h>

#ifdef MIRACAST_TYPE_ERYANET

#include <sys/socket.h>
#include <sys/time.h>
#include <sys/select.h>
#include <netdb.h>
#include <netdev.h>

#include <port_sm.h>
#include "ey_include.h"
#include "port_wlan.h"
#include "mheap_alloc.h"

#ifdef PKG_USING_CJSON
#include "cJSON.h"
#endif /* PKG_USING_CJSON */

#if(defined DRV_WLAN_TYPE && DRV_WLAN_TYPE == DRV_WLAN_AT_CLIENT)
#define EY_SIN_FAMILY         AF_AT
#elif(defined DRV_WLAN_TYPE && DRV_WLAN_TYPE == DRV_WLAN_SDIO_USB)
#define EY_SIN_FAMILY         AF_INET
#endif

#define MIRACAST_RATE_KBPS      (MIRACAST_BIT_PER_SECOND/1000)

#define TEST_WRITE_FILE         0
#define TEST_W_FRAME_COUNT_MAX  400
#define TEST_MODE               0xFF

#define EY_PORT_11111           11111
#define EY_PORT_11113           11113

#define EY_EVENT_START          0x01
#define EY_EVENT_SYNC           0x02
#define EY_EVENT_READY          0x04


struct
{
    volatile uint32_t first_init_flag : 1;
    volatile uint32_t init_flag : 1;
    volatile uint32_t write_file : 1;
    volatile uint32_t run_state : 2;
    volatile uint32_t stop_sync : 1;
    uint32_t  : 27;
#if(TEST_WRITE_FILE)
    uint32_t write_cnt;
    FILE *file;
    char file_name[16];
#endif /* TEST_WRITE_FILE */
    rt_mq_t mqhb;
    rt_event_t evt;
    rt_event_t evt_ready;

    rt_thread_t tid11111;
    rt_thread_t tid11113;
    rt_thread_t tidhb;
} _ey_mgnt;

struct tcp_payload_header
{
    uint8_t  sync_word[3];
    /*
      * 內容为 0x0， Data Payload 为 Video Data, 视频格式为 H.264.
      * 內容为 0x1， Data Payload 为 Audio Data, 音频格式为 MPEG Audio.
      * 內容为 0x2， Data Payload 为 WIFI SSID.
      * 內容为 0x3， Data Payload 为 WIFI password.
      * 內容为 0x4， Data Payload 为 Command mirror start.
      * 內容为 0x5， Data Payload 为 Command mirror stop.
      * 內容为 0x6， Data Payload 为视频宽高.
      * 內容为 0x7， Data Payload 为 Pic Data 格式为 JPEG
      * 內容为 0xF， Data Payload 为 Command ACK
     */
    uint8_t  type;
    uint32_t reserve;
    uint32_t payload_size;
};

union payload
{
    struct
    {
        uint16_t width;
        uint16_t height;
    };
    uint32_t time_stamp;
};

struct tcp_msg_header
{
    uint16_t reserve;
    uint8_t  head[2];
    uint32_t json_len;
    uint32_t bin_len;
};

#define PORT_11111_HEAD_SIZE    (sizeof(struct tcp_payload_header))
#define PORT_11113_HEAD_SIZE    (sizeof(struct tcp_msg_header)-sizeof(uint16_t))

struct sps_pps_type{
    uint32_t len;
    uint8_t data[256];
};
static struct sps_pps_type sps_pps;

#ifdef MIRACAST_SM_BUFF_TYPE_GLOBAL
static uint8_t gsmBuffIndex = 0;
static __attribute__((aligned(CACHE_LINE_SIZE))) uint8_t sm_buff[MIRACAST_DATA_QUE_COUNT][MIRACAST_DATA_MAX_FRAME_SIZE];
#endif

extern void hgics_ble_network_config_init(void);
extern void hgics_ble_set_ip(const char *ip_str);
extern int  hgic_iwpriv_blenc_start(char *ifname, int start, int channel);

static bool mirrorStart(int socket,
        uint16_t horizontal_width,
        uint16_t horizontal_height,
        uint16_t vertical_width,
        uint16_t vertical_height,
        uint8_t framerate,
        uint16_t bitrate)
{
    int ret;
    unsigned char msg[13] = {0};
    msg[0] = 'O';
    msg[1] = 'K';
    LOG_I("mirrorStart %d %d %d %d %d %d",
            horizontal_width,
            horizontal_height,
            vertical_width,
            vertical_height,
            framerate,
            bitrate);
    WriteUint16_LittleEndian(msg+2, horizontal_width);
    WriteUint16_LittleEndian(msg+4, horizontal_height);
    WriteUint16_LittleEndian(msg+6, vertical_width);
    WriteUint16_LittleEndian(msg+8, vertical_height);
    msg[10] = framerate;
    WriteUint16_LittleEndian(msg+11, bitrate);

    ret = send(socket, msg, sizeof(msg), 0);
    if (ret <= 0)
    {
        LOG_E("send error.");
        return false;
    }
    return true;
}

static uint32_t onTcpRecv(int socket, const struct tcp_payload_header *head, uint32_t timestamp, char *data, int len)
{
    uint8_t *op_sm_data = NULL;
    uint32_t op_sm_data_size = 0;
    uint32_t flag = 0;
    uint32_t payload_size = 0;
    uint32_t h264_size = 0;
    uint32_t temp_size = 0;
    union payload pl = {.time_stamp = timestamp};

    if(head->sync_word[0] == 0xAA &&
       head->sync_word[1] == 0xBB &&
       head->sync_word[2] == 0xCC)
    {
        LOG_D("sync[%02X:%02X:%02X],type[%X],payload_size[%d]",
                head->sync_word[0], head->sync_word[1], head->sync_word[2],
                head->type, len);
        switch (head->type) {
        case 0x00:
        {
            if(len > 0) {
#if(TEST_WRITE_FILE)
                if(_ey_mgnt.write_file == 1) {
                    if(_ey_mgnt.write_cnt < TEST_W_FRAME_COUNT_MAX) {
                        if(_ey_mgnt.file == NULL) {
                            _ey_mgnt.file = fopen(_ey_mgnt.file_name, "ab+");
                            if (_ey_mgnt.file == NULL) {
                                LOG_E("fopen fail\n");
                            }
                        }
                        if(_ey_mgnt.file) {
                            if (fwrite(data, 1, len, _ey_mgnt.file) != len) {
                                LOG_E("fwrite fail\n");
                                fclose(_ey_mgnt.file);
                                while(1);
                            }
                            _ey_mgnt.write_cnt++;
                            LOG_I("frame count:%d.", _ey_mgnt.write_cnt);
                            if(_ey_mgnt.write_cnt == TEST_W_FRAME_COUNT_MAX) {
                                fflush(_ey_mgnt.file);
                                fclose(_ey_mgnt.file);
                                _ey_mgnt.file = NULL;
                                _ey_mgnt.write_cnt = 0xFFFFFFFF;
                                LOG_I("line:%d, The file writing has been completed.");
                            }
                        }
                    }
                } else
#endif /* TEST_WRITE_FILE */
                {
                    // store sps and pps
                    if ( data[0] == 0x00 && data[1] == 0x00 && data[2] == 0x00 && data[3] == 0x01 &&
                        ((data[4] & 0x1F) == 0x07 || (data[4] & 0x1F) == 0x08))
                    {
                        op_sm_data = data - sps_pps.len;
                        if((data[4] & 0x1F) == 0x07)
                        {
                            sps_pps.len = 0;
                        }
                        rt_memcpy(sps_pps.data + sps_pps.len, data, len);
                        sps_pps.len += len;
                        rt_kprintf("-------------sps pps begin------------------\n\n");
                        for(int i = 0; i < sps_pps.len; i++) {
                            if(i != 0) {
                                if((i%8) == 0) rt_kprintf("    ");
                                if((i%16) == 0) rt_kprintf("\n");
                            }
                            rt_kprintf("%02X ", sps_pps.data[i]);
                        }
                        rt_kprintf("\n\n-------------------end-----------------------\n\n");
#if(defined MIRACAST_SM_BUFF_TYPE_MALLOC)
                        rt_free_align(op_sm_data);
#elif(defined MIRACAST_SM_BUFF_TYPE_HEAP_ALLOC)
                        mheap_free(op_sm_data);
#endif
                    } else {
                        port_sm_h264dec_wait_fifo_not_full();
#if(defined MIRACAST_SM_BUFF_TYPE_MALLOC)
                        op_sm_data = data - sps_pps.len;
                        flag = SM_ADDR_MALLOC_FLAG;
#elif(defined MIRACAST_SM_BUFF_TYPE_GLOBAL)
                        op_sm_data = sm_buff[gsmBuffIndex];
                        flag = SM_ADDR_GLOBAL_FLAG;
                        gsmBuffIndex++;
                        gsmBuffIndex %= MIRACAST_DATA_QUE_COUNT;
#else
                        op_sm_data = data - sps_pps.len;
                        flag = SM_ADDR_HEAP_ALLOC_FLAG;
#endif
                        rt_memcpy(op_sm_data, sps_pps.data, sps_pps.len);
                        port_sm_h264dec_send_pool(op_sm_data, len + sps_pps.len, flag);
                    }
                }
            }
            else
            {
                LOG_E("Invalid data, len:%d", len);
            }
        }break;
        case 0x04:
        {
            if(!mirrorStart(socket, MIRACAST_SCREEN_WIDTH, MIRACAST_SCREEN_HEIGHT,
                                    MIRACAST_SCREEN_WIDTH, MIRACAST_SCREEN_HEIGHT,
                                    MIRACAST_FRAME_RATE, MIRACAST_RATE_KBPS))
            {
                LOG_E("mirror err");
            }
            port_sm_h264dec_start();
            _ey_mgnt.run_state = EY_RUN_STATE_START;
        }break;
        case 0x06:
        {
            LOG_D("width: %d  height:%d.", pl.width, pl.height);
        }break;
        default:
            LOG_W("type: %d.", head->type);
            break;
        }
    }
    else
    {
        LOG_E("Invalid data");
    }
    return 0;
}

bool server_wait_ready(uint32_t timeout)
{
    uint32_t recved = 0;
    while(_ey_mgnt.evt_ready == NULL && recved < timeout/10) {
        rt_thread_delay(rt_tick_from_millisecond(10));
        recved++;
    }
    rt_err_t ret = rt_event_recv(_ey_mgnt.evt_ready, EY_EVENT_READY, RT_EVENT_FLAG_OR, timeout, &recved);
    if(ret != RT_EOK) {
        return false;
    }
    rt_thread_delay(rt_tick_from_millisecond(10));
    return true;
}

struct linger {
  int l_onoff;                /* option on/off */
  int l_linger;               /* linger time in seconds */
};

static int close_socket(int fd)
{
    int ret = 0;
    if(fd > 0) {
#if 0
        struct linger l = { .l_onoff = 1, .l_linger = 0 };
        setsockopt(fd, SOL_SOCKET, SO_LINGER, &l, sizeof(l));
#else
        shutdown(fd, SHUT_RDWR);  // 先关闭读写方向，发送 FIN
#endif
        ret = closesocket(fd);
    }
    return ret;
}

static void server11111_entry(void *argv)
{
    uint32_t mode = (uint32_t)argv;
    sps_pps.len = 0;
#ifdef LIB_WLAN_USING_HUGEIC
    if(mode != TEST_MODE) {
        hgics_ble_network_config_init();
    }
#endif

    int i = 0;
    uint32_t recved = 0;
    rt_event_recv(_ey_mgnt.evt, EY_EVENT_START, RT_EVENT_FLAG_OR, RT_WAITING_FOREVER, &recved);
    while(netdev_default->ip_addr.addr == 0) {
        rt_thread_mdelay(100);
        i += 1;
        if((i%5) == 0) {
            LOG_E("no ip address.");
        }
    }
    // 生成二维码 url
    //"https://appstore.eryanet.com?productid=f03aad9ac00ec5df&device=EY_A46B4009BD79&ssid=AIC-AP18BR320B&pwd=12345678&name=AP&mac=A46B4009BD79&IP=192.168.1.1&key=EYMOTOR12FCB99FD224DB2B22F5A7703&w=1024&h=600"

    char *ssid = rt_malloc(64);
    char *pswd = rt_malloc(64);
    rt_memset(ssid, 0, 64);
    rt_memset(pswd, 0, 64);
    if(port_wlan_get_ssid(ssid, 64) > 0 && port_wlan_get_pswd(pswd, 64) > 0) {
        char *qr_string = rt_malloc_align(1024, 64);
        rt_memset(qr_string, 0, 1024);
        uint32_t qr_len = snprintf(qr_string, 1024, "https://appstore.eryanet.com?productid=f03aad9ac00ec5df&device=EY_%02X%02X%02X%02X%02X%02X&ssid=%s&pwd=%s&name=AP&mac=%02X%02X%02X%02X%02X%02X&IP=%s&key=EYMOTOR12FCB99FD224DB2B22F5A7703&w=%d&h=%d",
                netdev_default->hwaddr[0],
                netdev_default->hwaddr[1],
                netdev_default->hwaddr[2],
                netdev_default->hwaddr[3],
                netdev_default->hwaddr[4],
                netdev_default->hwaddr[5],
                ssid, pswd,
                netdev_default->hwaddr[0],
                netdev_default->hwaddr[1],
                netdev_default->hwaddr[2],
                netdev_default->hwaddr[3],
                netdev_default->hwaddr[4],
                netdev_default->hwaddr[5], DHCPD_SERVER_IP, MIRACAST_SCREEN_WIDTH, MIRACAST_SCREEN_HEIGHT);
        if(qr_len < 1024) {
            port_sm_set_qr_code(qr_string, SM_ADDR_MALLOC_FLAG);
            LOG_I("url:%s", qr_string);
        } else {
            LOG_E("qr_string size too long");
            rt_free_align(qr_string);
        }
    }
    rt_free(ssid);
    rt_free(pswd);
    /* 创建一个socket，类型是SOCKET_STREAM，TCP 协议 */
    int sock_server = -1;
    if ((sock_server = socket(EY_SIN_FAMILY, SOCK_STREAM, 0)) < 0)
    {
        LOG_I("Socket error");
        goto __exit;
    }
    LOG_I("server port:11111,fd:%d", sock_server);

    /* 端口复用 */
    int opt = 1;
    setsockopt(sock_server, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    /* 打印网络接口的名称和IP地址 */
    LOG_I("netif: %s local ip: %s, MAC: %02X:%02X:%02X:%02X:%02X:%02X",
            netdev_default->name,
            inet_ntoa(netdev_default->ip_addr.addr),
            netdev_default->hwaddr[0],
            netdev_default->hwaddr[1],
            netdev_default->hwaddr[2],
            netdev_default->hwaddr[3],
            netdev_default->hwaddr[4],
            netdev_default->hwaddr[5]);

    /* 初始化本地的服务端地址 */
    struct sockaddr_in server_addr;
    server_addr.sin_family = EY_SIN_FAMILY;
    server_addr.sin_port = htons(EY_PORT_11111);
    server_addr.sin_addr.s_addr = netdev_default->ip_addr.addr;
    rt_memset(&(server_addr.sin_zero), 0, sizeof(server_addr.sin_zero));

    socklen_t addr_len = sizeof(struct sockaddr);
    if(bind(sock_server, (struct sockaddr*)&server_addr, addr_len) < 0)
    {
        LOG_I("bind fail!");
        goto __exit;
    }
    LOG_I("bind success");

    /* 监听 */
    if(listen(sock_server, 3) == -1)//3--指定同时能处理的最大连接要求，通常为 10 或者 5。 最大值可设至 128
    {
        LOG_I("listen fail!");
        goto __exit;
    }
    LOG_I("%s:listen [%s:%d] success", __FUNCTION__, inet_ntoa(server_addr.sin_addr.s_addr), htons(server_addr.sin_port));

    LOG_I("wait sync");
    if(mode != TEST_MODE)
    {
        rt_event_recv(_ey_mgnt.evt, EY_EVENT_SYNC, RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, RT_WAITING_FOREVER, &recved);
        rt_event_control(_ey_mgnt.evt, RT_IPC_CMD_RESET, 0);
#ifdef LIB_WLAN_USING_HUGEIC
        hgics_ble_set_ip(inet_ntoa(netdev_default->ip_addr.addr));
#endif
    }

    LOG_I("-11111 READY-");
    _ey_mgnt.run_state = EY_RUN_STATE_ACCEPT;
    rt_event_send(_ey_mgnt.evt_ready, EY_EVENT_READY);

    int ret;
    int sock_client = -1;
    struct sockaddr_in client_addr;
    struct tcp_payload_header header;
    char *recv_data = NULL;
    char *recv_data_last = NULL;
    char *discard_data = NULL;
    uint32_t time_stamp;
    int bytes_head = 0;
    int bytes_ts = 0;
    uint32_t recvValidLen = 0;
    uint32_t recvTotalLen = 0;
    uint32_t payload_size = 0;
    uint32_t payload_size_bk = 0;
    uint32_t discard_size = 0;
    uint32_t duration = 0;
    fd_set rfds;
    int max_fd = sock_server;
    struct timeval tv;
    uint8_t state = EY_RECV_STATE_BEGIN;//0-begin  1-recv head ing  2-recv timestamp ing  3-recv h264 data ing  4-data handle ing

    /* 接收并打印响应的数据 */
    rt_tick_t tick2 = 0;
    rt_tick_t tick1 = rt_tick_get();
    rt_tick_t tick = rt_tick_get();
    rt_tick_t tick_last = RT_TICK_MAX;

    while(1)
    {
        FD_ZERO(&rfds);
        FD_SET(sock_server, &rfds);
        if(sock_client > 0) FD_SET(sock_client, &rfds);

        max_fd = (sock_server > sock_client ? sock_server : sock_client);
        tv.tv_sec = 0;
        tv.tv_usec = 500000;
        ret = select(max_fd + 1, &rfds, NULL, NULL, &tv);
        LOG_D("select ret:%d", ret);
        if (ret < 0)
        {
            LOG_E("select err");
            if (sock_client >= 0)
            {
                ret = close_socket(sock_client);
                if(ret != 0)
                {
                    LOG_E("close err, ret:%d", ret);
                }
                sock_client = -1;
            }
            if(mode != TEST_MODE)
            {
                LOG_W("stop screen cast");
                port_sm_h264dec_stop();
            }
            continue;
        }

        /* 有新连接 */
        if (FD_ISSET(sock_server, &rfds))
        {
            LOG_I("port %d wait accept...\n", EY_PORT_11111);
            //等待连接---TCP通信服务器端使用
            int fd = accept(sock_server, (struct sockaddr*)&client_addr, &addr_len);//连接成功后返回新的套接字描述符专门用于与建立的客户端进行通信
            if(fd == -1)
            {
                LOG_I("port %d accept fail!", EY_PORT_11111);
                continue;
            }

            sock_client = fd;
            tv.tv_sec = 10;
            tv.tv_usec = 1000;
            setsockopt(sock_client, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
            setsockopt(sock_client, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
            rt_mq_send(_ey_mgnt.mqhb, &sock_client, sizeof(sock_client));
            LOG_I("port %d accept success", EY_PORT_11111);
            LOG_I("clifd = %d", sock_client);
            LOG_I("client ip:%s", inet_ntoa(client_addr.sin_addr));
            LOG_I("client port:%d\n", ntohs(client_addr.sin_port));
            mheap_info_print();
        }

        if (sock_client > 0 && FD_ISSET(sock_client, &rfds))
        {
            if(state == EY_RECV_STATE_BEGIN)
            {
                recvValidLen = 0;
                bytes_head = PORT_11111_HEAD_SIZE;
                bytes_ts = sizeof(time_stamp);
                state = EY_RECV_STATE_HEAD;
            }

            // recv head
            if(state == EY_RECV_STATE_HEAD)
            {
                int recvLen = recv(sock_client, ((char *)&header)+PORT_11111_HEAD_SIZE-bytes_head, bytes_head, 0);
                if(recvLen > 0)
                {
                    bytes_head -= recvLen;
                    recvValidLen += recvLen;
                    recvTotalLen += recvLen;
                } else {
                    int err = errno;
                    LOG_E("errno=%d, desc=%s", err, strerror(err));
                    goto recv_err;
                }

                if(bytes_head == 0)
                {
                    if(header.sync_word[0] != 0xAA || header.sync_word[1] != 0xBB || header.sync_word[2] != 0xCC)
                    {
                        LOG_E("recv err, bytes:%d, sync:%02X-%02X-%02X", recvLen,
                                header.sync_word[0], header.sync_word[1], header.sync_word[2]);
                        state = EY_RECV_STATE_BEGIN;
                        goto recv_continue;
                    }

                    LOG_D("recv [%s:%d] len:%d", inet_ntoa(client_addr.sin_addr), htons(client_addr.sin_port), recvLen);
                    payload_size = ReadUint32_LittleEndian((uint8_t *)&header.payload_size);
                    header.payload_size = payload_size;
                    if(payload_size == 0)
                    {
                        LOG_E("payload_size err");
                        state = EY_RECV_STATE_BEGIN;
                        goto recv_continue;
                    }

                    uint32_t h264_size = payload_size - sizeof(time_stamp);
                    if(h264_size > MIRACAST_DATA_MAX_FRAME_SIZE)
                    {
                        discard_size = h264_size - MIRACAST_DATA_MAX_FRAME_SIZE;
                        h264_size = MIRACAST_DATA_MAX_FRAME_SIZE;
                        LOG_W("payload_size[0x%X] is out of range, h264_size=%d, discard_size=%d", payload_size, h264_size, discard_size);
                        payload_size = h264_size + sizeof(time_stamp);
                    }
                    else
                    {
                        discard_size = 0;
                    }
                    state = EY_RECV_STATE_TS;
                    goto recv_continue;
                }
            }

            // 接收 time_stamp
            if(state == EY_RECV_STATE_TS)
            {
                int recvLen = recv(sock_client, ((char *)&time_stamp)+sizeof(time_stamp)-bytes_ts, bytes_ts, 0);
                if(recvLen > 0)
                {
                    bytes_ts -= recvLen;
                    recvValidLen += recvLen;
                    recvTotalLen += recvLen;
                } else {
                    int err = errno;
                    LOG_E("errno=%d, desc=%s", err, strerror(err));
                    goto recv_err;
                }
                if(bytes_ts == 0)
                {
                    payload_size -= sizeof(time_stamp);
                    payload_size_bk = payload_size;
                    if(payload_size > 0)
                    {
                        state = EY_RECV_STATE_H264;
#if(defined MIRACAST_SM_BUFF_TYPE_GLOBAL)
                        recv_data = &sm_buff[gsmBuffIndex][sps_pps.len];
#else
                        if(recv_data == NULL) {
                            uint32_t m_size = payload_size+sps_pps.len;
                            #if(defined MIRACAST_SM_BUFF_TYPE_MALLOC)
                            if((m_size % CACHE_LINE_SIZE) > 0) {
                                m_size = m_size - (m_size % CACHE_LINE_SIZE);
                                m_size += CACHE_LINE_SIZE;
                            }
                            recv_data = rt_malloc_align(m_size, CACHE_LINE_SIZE);
                            #elif(defined MIRACAST_SM_BUFF_TYPE_HEAP_ALLOC)
                            recv_data = mheap_alloc(m_size);
                            #endif
                            recv_data_last = recv_data;
                            if(recv_data != NULL) {
                                recv_data += sps_pps.len;
                            } else {
                                LOG_E("malloc fail(%d)", m_size);
                            }
                        }
#endif
                        goto recv_continue;
                    }
                    else {
                        state = EY_RECV_STATE_HANDLE;
                    }
                }
            }
            // 接收 h264 data
            if(state == EY_RECV_STATE_H264)
            {
                char *op_ptr = NULL;
                uint32_t op_size = 0;
                if(payload_size > 0)
                {
                    op_ptr = recv_data + payload_size_bk - payload_size;
                    op_size = payload_size;
                }
                else if (discard_size > 0)
                {
                    if(discard_data == NULL)
                    {
                        discard_data = rt_malloc(discard_size);
                        if(discard_data == NULL)
                        {
                            LOG_E("malloc fail(%d)", discard_size);
                        }
                    }
                    op_ptr = discard_data;
                    op_size = discard_size;
                }
                else
                {
                    op_size = 0;
                    LOG_E("op_size is 0");
                }
                LOG_D("op_ptr:0x%08X, op_size:%d, discard_data:0x%08X, discard_size:%d, payload_size:%d",
                        op_ptr, op_size, discard_data, discard_size, payload_size);
                if(op_ptr != NULL && op_size > 0)
                {
                    int recvLen = recv(sock_client, op_ptr, op_size, 0);
                    if(recvLen <= 0)
                    {
                        int err = errno;
                        LOG_E("errno=%d, desc=%s", err, strerror(err));
                        goto recv_err;
                    }

                    recvTotalLen += recvLen;
                    if(op_ptr != discard_data)
                    {
                        recvValidLen += recvLen;
                        payload_size -= recvLen;
                    } else {
                        discard_size -= recvLen;
                        LOG_W("%d bytes were discarded.", recvLen);
                    }
                    LOG_D("recv [%s:%d] len:%d", inet_ntoa(client_addr.sin_addr), htons(client_addr.sin_port), recvLen);
                }

                if(payload_size == 0 && discard_size == 0)
                {
                    state = EY_RECV_STATE_HANDLE;
                    if(discard_data != NULL)
                    {
                        rt_free(discard_data);
                        discard_data = NULL;
                    }
                }
            }

            if(state == EY_RECV_STATE_HANDLE)
            {
                if(mode != TEST_MODE)
                {
                    onTcpRecv(sock_client, &header, time_stamp, recv_data, payload_size_bk);
                    recv_data = NULL;
                    //onTcpRecv(sock_client, &header, time_stamp, &sm_buff[gsmBuffIndex][sps_pps.len], recvValidLen - PORT_11111_HEAD_SIZE - sizeof(time_stamp));
                }
                state = EY_RECV_STATE_BEGIN;
                tick_last = rt_tick_get();
            }
        }

recv_continue:
        tick = rt_tick_get();
        int offset = (tick >= tick_last ? (tick - tick_last) : (RT_TICK_MAX - tick_last + tick));
        if(_ey_mgnt.run_state == EY_RUN_STATE_START && sock_client > 0 && offset > 3*RT_TICK_PER_SECOND)
        {
            LOG_W("heart bit timeout. (%d-%d)", tick, tick_last);
            goto recv_timeout;
        }

        tick2 = rt_tick_get();
        duration = (tick2 > tick1 ? (tick2 - tick1) : (RT_TICK_MAX - tick1 + tick2));
        if(duration >= 5*RT_TICK_PER_SECOND)
        {
            LOG_I("port %d: %dKB/s (%d:%d) %d\n", EY_PORT_11111,
                        (((recvTotalLen / 1024) * 1000) / duration),  recvTotalLen, duration, state);
            recvTotalLen = 0;
            tick1 = rt_tick_get();
        }
        rt_thread_delay(2);//Release CPU usage permission
        continue;

recv_timeout:
recv_err:
        LOG_E("port %d recv err!\n", EY_PORT_11111);
#if(defined MIRACAST_SM_BUFF_TYPE_MALLOC || defined MIRACAST_SM_BUFF_TYPE_HEAP_ALLOC)
        if(recv_data != NULL) {
            #if(defined MIRACAST_SM_BUFF_TYPE_MALLOC)
            rt_free_align(recv_data_last);
            #elif(defined MIRACAST_SM_BUFF_TYPE_HEAP_ALLOC)
            mheap_free(recv_data_last);
            #endif
            recv_data = NULL;
        }
        if(discard_data)
        {
            rt_free(discard_data);
            discard_data = NULL;
        }
#endif
        sps_pps.len = 0;
        if (sock_client >= 0)
        {
            int close_fd = sock_client;
            sock_client = -1;
            rt_mq_send(_ey_mgnt.mqhb, &sock_client, sizeof(sock_client));

            ret = close_socket(close_fd);
            if(ret != 0)
            {
                LOG_E("close err, ret:%d", ret);
            }
        }

        if(mode != TEST_MODE)
        {
            LOG_W("stop screen cast");
            port_sm_h264dec_stop();
        }
        tick_last = RT_TICK_MAX;
        _ey_mgnt.run_state = EY_RUN_STATE_STOP;
        _ey_mgnt.stop_sync = 1;
        state = EY_RECV_STATE_BEGIN;
    }

__exit:
    if (sock_server >= 0)
        close_socket(sock_server);
    if (sock_client >= 0)
        close_socket(sock_client);
    rt_thread_delete(rt_thread_self());
    return;
}

static bool heartbeatSend(int socket)
{
    int ret = 0;
    static uint32_t count = 0;
    static unsigned char msg[32];

    if (count == 0)
    {
        uint32_t payload_size = 0;
        struct tcp_payload_header *ph = (struct tcp_payload_header *)msg;
        rt_memset(msg, 0, sizeof(msg));
        ph->sync_word[0] = 0xAA;
        ph->sync_word[1] = 0xBB;
        ph->sync_word[2] = 0xCC;
        ph->type = 0x0F;
        count += sizeof(struct tcp_payload_header);

        char *str = "{\"ver\":\"2.0\"}";
        rt_strcpy(&msg[count], str);
        payload_size = rt_strlen(str);
        WriteUint32_LittleEndian((uint8_t *)&ph->payload_size, payload_size);
        count += payload_size;
    }

    uint32_t send_size = count;
    while(send_size > 0)
    {
        ret = send(socket, msg+(count-send_size), send_size, 0);
        if(ret > 0)
        {
            if (ret != count)
            {
                LOG_W("send size:%d", ret);
            }
            send_size -= ret;
        }
        else
        {
            int err = errno;
            LOG_E("errno=%d, desc=%s", err, strerror(err));
            if (err == EAGAIN || err == EWOULDBLOCK) // 需要等待可写事件
            {
                continue;
            }
            LOG_E("send error. ret:%d", ret);
            return false;
        }

        rt_thread_delay(2);
    }

    return true;
}

static void server_heartbeat_entry(void *argv)
{
    int socket = -1;

    while(1)
    {
        rt_mq_recv(_ey_mgnt.mqhb, &socket, sizeof(socket), rt_tick_from_millisecond(2000));

        if(socket <= 0  || socket > 65535)
        {
            continue;
        }

        heartbeatSend(socket);

        rt_thread_delay(2);
    }
}

static void server11113_entry(void *argv)
{
    uint32_t mode = (uint32_t)argv;

    rt_thread_mdelay(100);

    if(mode != TEST_MODE)
    {
        uint32_t recved;
        rt_event_recv(_ey_mgnt.evt, EY_EVENT_START, RT_EVENT_FLAG_OR, RT_WAITING_FOREVER, &recved);
    }

    int i = 0;
    while(netdev_default->ip_addr.addr == 0)
    {
        rt_thread_mdelay(100);
        i += 1;
        if((i % 5) == 0)
        {
            LOG_E("no ip address.");
        }
    }

    /* 创建一个socket，类型是SOCKET_STREAM，TCP 协议 */
    int sock_server = -1;
    if ((sock_server = socket(EY_SIN_FAMILY, SOCK_STREAM, 0)) < 0)
    {
        LOG_E("Socket error");
        goto __exit;
    }

    LOG_I("server port:11113,fd:%d", sock_server);
    /* 打印网络接口的名称和IP地址 */
    LOG_I("netif: %s local ip: %s, MAC: %02X:%02X:%02X:%02X:%02X:%02X",
            netdev_default->name,
            inet_ntoa(netdev_default->ip_addr.addr),
            netdev_default->hwaddr[0],
            netdev_default->hwaddr[1],
            netdev_default->hwaddr[2],
            netdev_default->hwaddr[3],
            netdev_default->hwaddr[4],
            netdev_default->hwaddr[5]);

    /* 初始化本地的服务端地址 */
    struct sockaddr_in server_addr;
    server_addr.sin_family = EY_SIN_FAMILY;
    server_addr.sin_port = htons(EY_PORT_11113);
    server_addr.sin_addr.s_addr = netdev_default->ip_addr.addr;
    rt_memset(&(server_addr.sin_zero), 0, sizeof(server_addr.sin_zero));

    socklen_t addr_len = sizeof(struct sockaddr);
    if(bind(sock_server, (struct sockaddr*)&server_addr, addr_len) < 0)
    {
        LOG_E("bind fail!");
        goto __exit;
    }
    LOG_I("bind success");

    /* 监听 */
    if(listen(sock_server, 3) == -1)//3--指定同时能处理的最大连接要求，通常为 10 或者 5。 最大值可设至 128
    {
        LOG_E("listen fail!");
        goto __exit;
    }
    LOG_I("%s:listen [%s:%d] success", __FUNCTION__, inet_ntoa(server_addr.sin_addr.s_addr), htons(server_addr.sin_port));

    if(mode != TEST_MODE)
    {
        rt_event_send(_ey_mgnt.evt, EY_EVENT_SYNC);
    }

    int ret;
    uint32_t op_size = 0;
    char *op_ptr = NULL;
    uint8_t state = EY_RECV_STATE_BEGIN;//0-begin  1-recv head ing  2-recv json ing  3-recv bin ing  4-data handle ing
    int bytes_head = 0;
    int recvValidLen = 0;
    uint32_t recvTotalLen = 0;
    uint32_t tick1 = 0;
    uint32_t tick2 = 0;
    uint32_t duration = 0;

    struct tcp_msg_header msg_header;
    char *json_recv = NULL;
    char *bin_recv = NULL;
    tick1 = rt_tick_get();

    struct sockaddr_in client_addr;
    int sock_client = -1;

    LOG_I("-11113 READY-");

    while(1)
    {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(sock_server, &rfds);
        if(sock_client > 0) FD_SET(sock_client, &rfds);

        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 500000;
        int max_fd = (sock_server > sock_client ? sock_server : sock_client);
        ret = select(max_fd + 1, &rfds, NULL, NULL, &tv);  //ret: >0 have new data =0 timeout <0 error
        LOG_D("select ret:%d", ret);
        if (ret < 0)
        {
            LOG_E("select err");
            if (sock_client >= 0)
            {
                ret = close_socket(sock_client);
                if(ret != 0)
                {
                    LOG_E("close err, ret:%d", ret);
                }
                sock_client = -1;
            }
            continue;
        }

        /* 有新连接 */
        if (FD_ISSET(sock_server, &rfds))
        {
            LOG_I("port %d wait accept...\n", EY_PORT_11113);
            //等待连接---TCP通信服务器端使用
            int fd = accept(sock_server, (struct sockaddr*)&client_addr, &addr_len);//连接成功后返回新的套接字描述符专门用于与建立的客户端进行通信
            if(fd == -1)
            {
                LOG_I("port %d accept fail!", EY_PORT_11113);
                continue;
            }

            sock_client = fd;
            tv.tv_sec = 10;
            tv.tv_usec = 1000;
            setsockopt(sock_client, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
            setsockopt(sock_client, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
            LOG_I("port %d accept success", EY_PORT_11113);
            LOG_I("clifd = %d", sock_client);
            LOG_I("client ip:%s", inet_ntoa(client_addr.sin_addr));
            LOG_I("client port:%d\n", ntohs(client_addr.sin_port));
            ey_json_report(sock_client, EY_JSON_OP_FUNCSWITCH);
        }

        if (sock_client > 0 && FD_ISSET(sock_client, &rfds))
        {
            if(state == EY_RECV_STATE_BEGIN)
            {
                recvValidLen = 0;
                bytes_head = PORT_11113_HEAD_SIZE;
                state = EY_RECV_STATE_HEAD;
            }

            // recv head
            if(state == EY_RECV_STATE_HEAD)
            {
                int recvLen = recv(sock_client, msg_header.head+PORT_11113_HEAD_SIZE-bytes_head, bytes_head, 0);
                if(recvLen > 0)
                {
                    bytes_head -= recvLen;
                    recvValidLen += recvLen;
                    recvTotalLen += recvLen;
                } else {
                    int err = errno;
                    LOG_E("errno=%d, desc=%s", err, strerror(err));
                    goto recv_err;
                }

                if(bytes_head == 0)
                {
                    if(msg_header.head[0] != 'E' || msg_header.head[1] != 'Y')
                    {
                        LOG_E("recv err, bytes:%d, sync:%c-%c", recvLen, msg_header.head[0], msg_header.head[1]);
                        state = EY_RECV_STATE_BEGIN;
                        goto recv_continue;
                    }

                    LOG_D("recv [%s:%d] len:%d", inet_ntoa(client_addr.sin_addr), htons(client_addr.sin_port), recvLen);
                    msg_header.json_len = ReadUint32_BigEndian((uint8_t *)&msg_header.json_len);
                    msg_header.bin_len = ReadUint32_BigEndian((uint8_t *)&msg_header.bin_len);
                    LOG_I("json len:%d, bin len:%d", msg_header.json_len, msg_header.bin_len);

                    recvValidLen = 0;
                    if(0 < msg_header.json_len && msg_header.json_len < MIRACAST_TCP_JSON_SIZE_MAX)
                    {
                        json_recv = rt_malloc((msg_header.json_len>>2)<<2+4);
                        state = EY_RECV_STATE_JSON;
                    }
                    if(0 < msg_header.bin_len && msg_header.bin_len < MIRACAST_TCP_BIN_SIZE_MAX)
                    {
                        bin_recv = rt_malloc((msg_header.bin_len>>2)<<2+4);
                        if(state == EY_RECV_STATE_HEAD)
                        {
                            state = EY_RECV_STATE_BIN;
                        }
                    }
                    if(state == EY_RECV_STATE_HEAD)
                    {
                        LOG_E("json and bin data len err");
                        state = EY_RECV_STATE_BEGIN;
                    }
                    goto recv_continue;
                }
            }

            // recv json and bin
            if(state == EY_RECV_STATE_JSON || state == EY_RECV_STATE_BIN)
            {
                if(state == EY_RECV_STATE_JSON)
                {
                    if(json_recv != NULL && msg_header.json_len > 0)
                    {
                        op_ptr = json_recv + recvValidLen;
                        op_size = msg_header.json_len - recvValidLen;
                    }
                    else
                    {
                        op_size = 0;
                        LOG_E("op_size is 0");
                    }
                }
                else if(state == EY_RECV_STATE_BIN)
                {
                    if(bin_recv != NULL && msg_header.bin_len > 0)
                    {
                        op_ptr = bin_recv + recvValidLen;
                        op_size = msg_header.bin_len - recvValidLen;
                    }
                    else
                    {
                        op_size = 0;
                        LOG_E("op_size is 0");
                    }
                }

                LOG_D("op_ptr:0x%08X, op_size:%d, recvValidLen:0x%08X", op_ptr, op_size, recvValidLen);

                if(op_ptr != NULL && op_size > 0)
                {
                    int recvLen = recv(sock_client, op_ptr, op_size, 0);
                    if(recvLen <= 0)
                    {
                        int err = errno;
                        LOG_E("errno=%d, desc=%s", err, strerror(err));
                        goto recv_err;
                    }

                    recvTotalLen += recvLen;
                    recvValidLen += recvLen;
                    LOG_D("recv [%s:%d] len:%d", inet_ntoa(client_addr.sin_addr), htons(client_addr.sin_port), recvLen);
                }
                LOG_D("recvValidLen:%d\n", recvValidLen);
                if(state == EY_RECV_STATE_JSON && recvValidLen >= msg_header.json_len)
                {
                    recvValidLen = 0;
                    state = (msg_header.bin_len > 0 ? EY_RECV_STATE_BIN : EY_RECV_STATE_HANDLE);
                }
                else if(state == EY_RECV_STATE_BIN && recvValidLen >= msg_header.bin_len)
                {
                    recvValidLen = 0;
                    state = EY_RECV_STATE_HANDLE;
                }
            }

            if(state == EY_RECV_STATE_HANDLE)
            {
                if(json_recv)
                {
                    ey_json_rx_handle(json_recv, msg_header.json_len);
                    rt_free(json_recv);
                    json_recv = NULL;
                }
                if(bin_recv)
                {
                    ey_bin_rx_handle(bin_recv, msg_header.bin_len);
                    rt_free(bin_recv);
                    bin_recv = NULL;
                }
                state = EY_RECV_STATE_BEGIN;
            }
        }

        tick2 = rt_tick_get();
        duration = (tick2 > tick1 ? (tick2 - tick1) : (RT_TICK_MAX - tick1 + tick2));
        if(duration >= 5*RT_TICK_PER_SECOND)
        {
//            LOG_I("port %d: %dKB/s (%d:%d) %d\n", EY_PORT_11113,
//                        (((recvTotalLen / 1024) * 1000) / duration),  recvTotalLen, duration, state);
            recvTotalLen = 0;
            tick1 = rt_tick_get();
        }

recv_continue:
        if(_ey_mgnt.stop_sync == 0) {
            rt_thread_delay(2);//Release CPU usage permission
            continue;
        }

recv_err:
        if(json_recv)
        {
            rt_free(json_recv);
            json_recv = NULL;
        }
        if(bin_recv)
        {
            rt_free(bin_recv);
            bin_recv = NULL;
        }
        if (sock_client >= 0)
        {
            ret = close_socket(sock_client);
            if(ret != 0)
            {
                LOG_E("close err, ret:%d", ret);
            }
            sock_client = -1;
        }
        _ey_mgnt.stop_sync = 0;
        state = EY_RECV_STATE_BEGIN;
    }

__exit:
    if (sock_server >= 0)
        close_socket(sock_server);
    if (sock_client >= 0)
        close_socket(sock_client);
    rt_thread_delete(rt_thread_self());
    return;
}


#define THREAD_PRIORITY    16
#define THREAD_STACK_SIZE  2048
#define THREAD_TIMESLICE   5
void eryanet_server_start(uint8_t mode)
{
    if(_ey_mgnt.first_init_flag == 0) {
        rt_memset(&_ey_mgnt, 0, sizeof(_ey_mgnt));
        _ey_mgnt.first_init_flag = 1;
    }

    if(_ey_mgnt.init_flag == 0)
    {
        _ey_mgnt.init_flag = 1;
        if(_ey_mgnt.evt == NULL) {
            _ey_mgnt.evt = rt_event_create("e_sm", RT_IPC_FLAG_PRIO);
            if(_ey_mgnt.evt == NULL) {
                LOG_E("evt create failed!");
                goto __exit;
            }
        }
        if(_ey_mgnt.evt_ready == NULL) {
            _ey_mgnt.evt_ready = rt_event_create("e_smr", RT_IPC_FLAG_PRIO);
            if(_ey_mgnt.evt_ready == NULL) {
                LOG_E("evt_ready create failed!");
                goto __exit;
            }
        }
        if(_ey_mgnt.mqhb == NULL) {
            _ey_mgnt.mqhb = rt_mq_create("mqhb", sizeof(int), 1, RT_IPC_FLAG_PRIO);
            if(_ey_mgnt.mqhb == NULL) {
                LOG_E("mqhb create failed!");
                goto __exit;
            }
        }
        if(_ey_mgnt.tid11111 == NULL) {
            _ey_mgnt.tid11111 = rt_thread_create("s11111", server11111_entry, (void *)(uint32_t)mode, 2*THREAD_STACK_SIZE, THREAD_PRIORITY, THREAD_TIMESLICE);
            if(_ey_mgnt.tid11111)
            {
                rt_thread_startup(_ey_mgnt.tid11111);
            } else {
                LOG_E("tid s11111 create failed!");
                goto __exit;
            }
        }
        if(_ey_mgnt.tid11113 == NULL) {
            _ey_mgnt.tid11113 = rt_thread_create("s11113", server11113_entry, (void *)(uint32_t)mode, 2*2048, THREAD_PRIORITY, THREAD_TIMESLICE);
            if(_ey_mgnt.tid11113)
            {
                rt_thread_startup(_ey_mgnt.tid11113);
            } else {
                LOG_E("tid s11113 create failed!");
                goto __exit;
            }
        }
        if(_ey_mgnt.tidhb == NULL) {
            _ey_mgnt.tidhb = rt_thread_create("heartbeat", server_heartbeat_entry, NULL, 2*2048, THREAD_PRIORITY-1, THREAD_TIMESLICE);
            if(_ey_mgnt.tidhb)
            {
                rt_thread_startup(_ey_mgnt.tidhb);
            } else {
                LOG_E("tid heartbeat create failed!");
                goto __exit;
            }
        }
    } else {
        LOG_E("server is running.");
    }

    if(_ey_mgnt.evt) {
        rt_event_send(_ey_mgnt.evt, EY_EVENT_START);
    }

__exit:
    return;
}

int eryanet_tcp_server(int argc, char *argv[])
{
    if(argc > 1 && *(argv[1]) == '1') {
        eryanet_server_start(TEST_MODE);
    } else {
        eryanet_server_start(0);
    }
    return 0;
}
MSH_CMD_EXPORT(eryanet_tcp_server, eryanet tcp server test);

#if(TEST_WRITE_FILE)
int eryanet(int argc, char *argv[])
{
    if(argc > 1) {
        if(*(argv[1]) == '0') {
            _ey_mgnt.write_file = 0;
        } else if(argc == 3){
            rt_memset(_ey_mgnt.file_name, 0, sizeof(_ey_mgnt.file_name));
            rt_strcpy(_ey_mgnt.file_name, argv[2]);
            _ey_mgnt.write_cnt = 0;
            _ey_mgnt.write_file = 1;
        }
    }
    return 0;
}
MSH_CMD_EXPORT(eryanet, eryanet debug);
#endif /* TEST_WRITE_FILE */

#endif /* MIRACAST_TYPE_ERYANET */
