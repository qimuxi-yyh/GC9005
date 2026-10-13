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
//#include <lwip/sockets.h>

#define DBG_TAG     "LOOP"
#define DBG_LVL     DBG_LOG
#include <rtdbg.h>

// ==================== UDP服务器线程 ====================
static void udp_server_thread(void *arg)
{
    int server_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    char recv_buf[1024];

    // 创建监听socket
    server_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (server_sock < 0) {
        LOG_E("server: create socket fail\n");
        goto err;
    }

    // 绑定到环回地址
    rt_memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    server_addr.sin_port = htons(9877);

    if (bind(server_sock, (const struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        LOG_E("server: bind fail\n");
        goto err;
    }

    LOG_I("server: bind success\n");
    int ret = 0;
    // 接收并回显数据
    while (1) {
        ret = recvfrom(server_sock, recv_buf, sizeof(recv_buf) - 1, 0, (struct sockaddr*)&client_addr, &client_len);
        if (ret > 0) {
            ret = sendto(server_sock, recv_buf, 23, 0, (struct sockaddr*)&client_addr, client_len);
            if (ret > 0) {
                ret = recvfrom(server_sock, recv_buf, sizeof(recv_buf) - 1, 0, (struct sockaddr*)&client_addr, &client_len);
                if (ret > 0) {
                    ret = sendto(server_sock, recv_buf, 2, 0, (struct sockaddr*)&client_addr, client_len);
                    if (ret <= 0) {
                        LOG_E("server: sendto err\n");
                    }
                } else {
                    LOG_E("server: recvfrom err\n");
                }
            } else {
                LOG_E("server: sendto err\n");
            }
        } else {
            LOG_E("server: recvfrom err\n");
        }
        rt_thread_delay(1);
    }
err:
    closesocket(server_sock);
    rt_thread_delete(rt_thread_self());
}
struct iovec {
  void  *iov_base;
  size_t iov_len;
};
// ==================== TCP客户端线程 ====================
static void udp_client_thread(void *arg)
{
    int id = (int)arg;
    int client_sock;
    struct sockaddr_in server_addr;
    const char *test_msg = "012345678901234567890123456789012345678901234567890123456789";
    char recv_buf[1024];

    // 创建socket
    client_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (client_sock < 0) {
        LOG_I("client[%d]: create socket fail\n", id);
        goto err;
    }

    rt_memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    server_addr.sin_port = htons(0);

    if (bind(client_sock, (const struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        LOG_I("client: bind fail\n");
        goto err;
    }

    // 连接服务器
    server_addr.sin_port = htons(9877);
    if (connect(client_sock, (const struct sockaddr *)&server_addr, sizeof(server_addr))) {
        LOG_I("client: connect fail\n");
        goto err;
    }

    int ret = 0;
    struct timeval timeout;
    fd_set fds;
    struct iovec iovec[2];
    struct msghdr msghdr;
    char cookie[24];
    iovec[0].iov_base = cookie;
    iovec[0].iov_len = 24;
    iovec[1].iov_base = "012345789";
    iovec[1].iov_len = 10;
    memset(&msghdr, 0, sizeof(msghdr));
    msghdr.msg_iov = &iovec[0];
    msghdr.msg_iovlen = 2;
    while(1)
    {
        ret = send(client_sock, test_msg, 10, 0);
        if (ret != 10) {
            LOG_E("client: send err\n");
        }

        ret = recv(client_sock, recv_buf, 23, 0);
        if (ret != 23) {
            LOG_E("client: recv err\n");
        }

        ret = sendmsg(client_sock, &msghdr, 0);
        if(ret <= 0) {
            LOG_E("client: sendmsg err\n");
        }

        FD_ZERO(&fds);
        FD_SET(client_sock, &fds);
        timeout.tv_sec = 0;
        timeout.tv_usec = 5000000;
        ret = select(client_sock + 1, &fds, NULL, NULL, &timeout);
        if(ret > 0)
        {
            ret = recv(client_sock, recv_buf, 2, MSG_DONTWAIT);
            if (ret != 2) {
                LOG_E("client: recv err\n");
            }
        } else if(ret = 0) {
            LOG_E("client: select timeout\n");
        } else {
            LOG_E("client: select err\n");
        }
        rt_kprintf("\n\n\n\n\n\n\n\n");
        rt_thread_delay(1000);
    }

err:
    closesocket(client_sock);
    rt_thread_delete(rt_thread_self());
}

static rt_err_t udp_loop_test2(int argc, char** argv)
{
    // 2. 启动服务器（在NO_SYS模式下顺序执行）
    LOG_I("\n--- start server ---\n");
    rt_thread_t th0 = rt_thread_create("server", udp_server_thread, NULL, 4096, 22, 5);
    if(th0) rt_thread_startup(th0);

    rt_thread_delay(200);
    // 3. 启动客户端
    LOG_I("\n--- start client ---\n");
    rt_thread_t th1 = rt_thread_create("client1", udp_client_thread, (void *)1, 4096, 23, 5);
    if(th1) rt_thread_startup(th1);

    return 0;
}

MSH_CMD_EXPORT(udp_loop_test2, udp loop test2);


