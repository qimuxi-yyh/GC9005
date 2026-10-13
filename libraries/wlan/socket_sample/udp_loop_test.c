/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-17     huyt       the first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include "drv_common.h"

#include <sys/socket.h>
#include <sys/time.h>
#include <sys/select.h>
#include <netdb.h>
#include <netdev.h>
#include <string.h>
#include <stdio.h>

#define DBG_TAG     "LOOP"
#define DBG_LVL     DBG_LOG
#include <rtdbg.h>

// 确保 lwipopts.h 包含以下配置：
// #define LWIP_HAVE_LOOPIF        1
// #define LWIP_SOCKET             1  // 启用Socket API
// #define LWIP_NETCONN            1  // 启用NETCONN API
// #define LWIP_NETCONN_SEM_PER_THREAD 1 // 每线程信号量

#if 0
// 全局变量
static struct netif loop_netif;

// ==================== LWIP环回接口初始化 ====================
void lwip_loopback_init(void) {
    // 初始化LWIP协议栈
    lwip_init();

    // 添加环回接口（自动配置127.0.0.1）
#if NO_SYS
    netif_add(&loop_netif, NULL, NULL, NULL, NULL,
              netif_loopif_init, ip_input);
#else
    netif_add(&loop_netif, NULL, NULL, NULL, NULL,
              netif_loopif_init, tcpip_input);
#endif

    // 启用接口
    netif_set_default(&loop_netif);
    netif_set_up(&loop_netif);
    netif_set_link_up(&loop_netif);

    LOG_I("环回接口初始化完成: %s\n", ip4addr_ntoa(netif_ip4_addr(&loop_netif)));
}
#endif

// ==================== TCP服务器线程 ====================
static void udp_server_thread(void *arg)
{
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    char recv_buf[1024];

    // 创建监听socket
    server_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (server_sock < 0) {
        LOG_I("server: create socket fail\n");
        return;
    }

    // 绑定到环回地址
    rt_memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    server_addr.sin_port = htons(5004);

    if (bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        LOG_I("server: bind fail\n");
        closesocket(server_sock);
        return;
    }

    LOG_I("server: bind success\n");
    int recv_len = 0;
    // 接收并回显数据
    while (1) {
        recv_len = recvfrom(server_sock, recv_buf, sizeof(recv_buf) - 1, 0, (struct sockaddr*)&client_addr, &client_len);
        if (recv_len > 0) {
            recv_buf[recv_len] = '\0';
            LOG_I("server recvform %s:%d : %s\n",
                   inet_ntoa(client_addr.sin_addr),
                   ntohs(client_addr.sin_port),
                   recv_buf);

            // 回显数据（发送回客户端）
            sendto(server_sock, recv_buf, recv_len, 0,
                   (struct sockaddr*)&client_addr, client_len);
            LOG_I("server send success\n");
        }
        rt_thread_delay(1000);
    }

    closesocket(client_sock);
    closesocket(server_sock);
}

// ==================== TCP客户端线程 ====================
static void udp_client_thread(void *arg)
{
    int id = (int)arg;
    int sock;
    struct sockaddr_in server_addr;
    const char *test_msg = "Hello Socket Loopback!";
    char recv_buf[1024];

    // 创建socket
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        LOG_I("client[%d]: create socket fail\n", id);
        return;
    }

    // 连接服务器
    rt_memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    server_addr.sin_port = htons(5004);

    int recv_len = 0;
    int recv_flag = 0;
    socklen_t server_len = sizeof(server_addr);
    struct timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 500000;
    fd_set wfds;
    int ret = 0;
    while(1)
    {
        if(recv_flag == 0) {
            // 发送数据
            sendto(sock, test_msg, strlen(test_msg), 0, (struct sockaddr*)&server_addr, sizeof(server_addr));
            LOG_I("client[%d] send: %s\n", id, test_msg);
            recv_flag = 1;
        }
        // 接收回显
        recv_len = recvfrom(sock, recv_buf, sizeof(recv_buf) - 1, MSG_DONTWAIT, (struct sockaddr*)&server_addr, &server_len);;
        if (recv_len > 0) {
            recv_buf[recv_len] = '\0';
            LOG_I("client[%d] recv: %s\n", id, recv_buf);
            recv_flag = 0;
        } else {
            LOG_E("client[%d] recv err\n");
        }
        rt_thread_delay(1000);
    }

    closesocket(sock);
}

static rt_err_t udp_loop_test(int argc, char** argv)
{
    // 1. 初始化LWIP和环回接口
//    lwip_loopback_init();

    // 2. 启动服务器（在NO_SYS模式下顺序执行）
    LOG_I("\n--- start server ---\n");
    rt_thread_t th0 = rt_thread_create("server", udp_server_thread, NULL, 4096, 16, 5);
    if(th0) rt_thread_startup(th0);

    rt_thread_delay(1000);
    // 3. 启动客户端
    LOG_I("\n--- start client ---\n");
    rt_thread_t th1 = rt_thread_create("client1", udp_client_thread, (void *)1, 4096, 16, 5);
    if(th1) rt_thread_startup(th1);

    return 0;
}

MSH_CMD_EXPORT(udp_loop_test, udp loop test);


