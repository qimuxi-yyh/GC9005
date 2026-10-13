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

#define DBG_TAG     "T.tcpiftest"
#define DBG_LVL     DBG_INFO
#include <rtdbg.h>

#ifdef RT_USING_WIFI
#include <sys/socket.h>
#include <netdb.h>
#include <netdev.h>

#if(defined MIRACAST_TYPE_ERYANET)
#include "port_sm.h"
#endif /* MIRACAST_TYPE_ERYANET */

#if(defined DRV_WLAN_TYPE && DRV_WLAN_TYPE == DRV_WLAN_AT_CLIENT)
#define TEST_SIN_FAMILY         AF_AT
#elif(defined DRV_WLAN_TYPE && DRV_WLAN_TYPE == DRV_WLAN_SDIO_USB)
#define TEST_SIN_FAMILY         AF_INET
#else
#endif


#define TEST_WRITE_FILE         0
#define TEST_PORT_11111         11111
#define TEST_PORT_11113         11113
#define TEST_BUFSZ              1500//1460
#define TEST_RECV_LEN           4
static const char *send_data = "Hello Test TCP Server";

struct tcp_header
{
    uint8_t sync_word[3];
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
     *
     * */
    uint8_t type;
    uint32_t reserve;
    uint32_t payload_size;
};
struct tcp_data_payload
{
    union{
        struct{
            uint16_t width;
            uint16_t height;
        };
        uint32_t time_stamp;
    };
    uint8_t av_frame[TEST_BUFSZ-12];
};
struct tcp_data_protocol
{
    struct tcp_header header;
    struct tcp_data_payload data;
};

extern unsigned int com_jiffies_to_msecs(unsigned int ticks);

#define TEST_RECV_BUFF_SIZE     10240
static void server11111_entry(void *argv)
{
    int ret, i;
    char *recv_data;
    struct hostent *host;
    int sock_server = -1, sock_client = -1, bytes_received, recvedLen;
    int bytes_head = 12;
    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(struct sockaddr);
    struct netdev *netdev = netdev_get_by_name("w0");
    if(netdev == NULL) {
        LOG_E("netdev is NULL");
        goto __exit;
    }

    recv_data = rt_malloc_align(TEST_RECV_BUFF_SIZE, 4);
    if (recv_data == RT_NULL)
    {
        LOG_E("No memory");
        goto __exit;
    }

    /* 创建一个socket，类型是SOCKET_STREAM，TCP 协议 */
    if ((sock_server = socket(TEST_SIN_FAMILY, SOCK_STREAM, 0)) < 0)
    {
        LOG_I("Socket error");
        goto __exit;
    }
    /* 打印网络接口的名称和IP地址 */
    LOG_I("netif: %s local ip: %s, MAC: %02X:%02X:%02X:%02X:%02X:%02X",
            netdev->name,
            inet_ntoa(netdev->ip_addr.addr),
            netdev->hwaddr[0],
            netdev->hwaddr[1],
            netdev->hwaddr[2],
            netdev->hwaddr[3],
            netdev->hwaddr[4],
            netdev->hwaddr[5]);
    /* 初始化本地的服务端地址 */
    server_addr.sin_family = TEST_SIN_FAMILY;
    server_addr.sin_port = htons(TEST_PORT_11111);
    server_addr.sin_addr.s_addr = netdev->ip_addr.addr;
    rt_memset(&(server_addr.sin_zero), 0, sizeof(server_addr.sin_zero));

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
    LOG_I("listen [%s:%d] success", inet_ntoa(server_addr.sin_addr.s_addr), htons(server_addr.sin_port));

    unsigned int rx_total_len = 0;
    unsigned int tick1 = 0;
    unsigned int tick2 = 0;
    unsigned int duration = 0;
    uint32_t payload_size = 0;
    uint32_t h264_size = 0;
    uint8_t try_count = 0;
    while(1)
    {
        __wait_accept:
        LOG_I("wait accept...");
        //等待连接---TCP通信服务器端使用
        sock_client = accept(sock_server,(struct sockaddr*)&client_addr, &addr_len);//连接成功后返回新的套接字描述符专门用于与建立的客户端进行通信
        if(sock_client == -1)
        {
            LOG_I("accept fail!");
            continue;
        }
        LOG_I("accept success");
        LOG_I("clifd = %d", sock_client);
        LOG_I("client ip:%s", inet_ntoa(client_addr.sin_addr));
        LOG_I("client port:%d", ntohs(client_addr.sin_port));

        rx_total_len = 0;
        tick1 = rt_tick_get();
        try_count = 0;
        while(1)
        {
            recvedLen = 0;
            payload_size = TEST_RECV_BUFF_SIZE;
            LOG_D("recv [%s:%d] len:%d", inet_ntoa(client_addr.sin_addr), htons(client_addr.sin_port), bytes_received);

            do{
                bytes_received = recv(sock_client, recv_data+recvedLen, payload_size, 0);
                if(bytes_received <= 0)
                {
                    LOG_E("%d:recv err", __LINE__);
                    try_count++;
                    if(try_count > 6)
                    {
                        if (sock_client >= 0)
                            closesocket(sock_client);
                        goto __wait_accept;
                    }
                    break;
                }
                rx_total_len += bytes_received;
                recvedLen    += bytes_received;
                payload_size -= bytes_received;
                LOG_D("recv [%s:%d] len:%d", inet_ntoa(client_addr.sin_addr), htons(client_addr.sin_port), bytes_received);
            }while(payload_size > 0);

            tick2 = rt_tick_get();
            duration = com_jiffies_to_msecs((tick2 - tick1));
            if (duration >= 5000) {
                LOG_I("port[11111]: %dKB/s (%d:%d)\n",
                            (((rx_total_len / 1024) * 1000) / duration),  rx_total_len, duration);
                rx_total_len = 0;
                tick1 = rt_tick_get();
            }
        }
    }

__exit:
    if (recv_data)
        rt_free_align(recv_data);
    if (sock_server >= 0)
        closesocket(sock_server);
    if (sock_client >= 0)
        closesocket(sock_client);
    return;
}
#define THREAD_PRIORITY    20
#define THREAD_STACK_SIZE  1024*6
#define THREAD_TIMESLICE   5
static int tcp_server_iftest(int argc, char *argv[])
{
    static uint8_t init_flag = 0;
    if(init_flag == 0)
    {
        init_flag = 1;
        rt_thread_t tid;
        tid = rt_thread_create("s11111", server11111_entry, NULL, THREAD_STACK_SIZE, THREAD_PRIORITY, THREAD_TIMESLICE);
        if(tid)
        {
            rt_thread_startup(tid);
        } else {
            LOG_E("tid s11111 create failed!");
            goto __exit;
        }
    } else {
        LOG_E("server is running.");
    }
__exit:
    return 0;
}
/* 导出到 msh 命令列表中 */
MSH_CMD_EXPORT(tcp_server_iftest, tcp server iftest);
#endif /* RT_USING_WIFI */
