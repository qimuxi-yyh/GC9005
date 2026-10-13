#include <rtthread.h>
#include <rtdevice.h>
#include "string.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <errno.h>
#ifdef RT_USING_SAL
#include "sys/socket.h"
#include "sys/select.h"
#include <fcntl.h>
#else
#include "lwip/sockets.h"
#endif

// 服务器配置
#define DEFAULT_SERVER_IP    "192.168.1.2"  // 改为你的Windows服务器IP
#define SERVER_PORT  10922
#define CLIENT_COUNT 3                // 客户端数量

// 全局变量
static char server_ip[16] = DEFAULT_SERVER_IP;  // 存储服务器IP

// 简单的非阻塞设置函数

#ifdef RT_USING_SAL
int32_t test_set_sock_noBlocked(int* sock, bool noblock)
{
    int flags = fcntl(*sock, F_GETFL, 0);
    if (flags < 0) {
        rt_kprintf("[ec_link]fcntl get failed, flags=%d, errno=%d\n", errno, flags);
        return -1;
    }
    if (noblock) {
        flags |= O_NONBLOCK;
    } else {
        flags &= ~O_NONBLOCK;
    }
    flags = fcntl(*sock, F_SETFL, flags);
    if (flags < 0) {
        rt_kprintf("[ec_link]fcntl set failed, flags=%d, errno=%d\n", errno, flags);
        return -1;
    }
    return 0;
}
#else
int32_t test_set_sock_noBlocked(int* sock, bool noblock)
{
    int nonblock = noblock ? 1 : 0;
    int ret = lwip_ioctl(*sock, FIONBIO, &nonblock); 
    if (ret != 0) {
        rt_kprintf("[ec_link]ioctl: failed to ioctl  ret=%d, errno=%d\n", ret, errno);
        return ret;
    }    
    return 0;
}
#endif

#include <netdb.h>
#include <netdev.h>
// 连接单个客户端
static int connect_client(int client_id, const char *ip)
{
    int sock;  
    rt_kprintf("[ec_link]Client[%d]: Creating socket...\n", client_id);
    
    // 创建socket
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        rt_kprintf("[ec_link]Client[%d]: socket() failed: %d\n", client_id, errno);
        return -1;
    }
   
    // 设置为非阻塞
    rt_kprintf("[ec_link]Client[%d]: sock: %d\n", client_id, sock);
    if(test_set_sock_noBlocked(&sock,true))
    {
        rt_kprintf("[ec_link]Client[%d]: set socket non-blocking failed\n", client_id);
        closesocket(sock);
        return -1;
    }
    
    struct sockaddr_in tcpAddr;
    rt_memset(&tcpAddr, 0, sizeof(struct sockaddr_in));
    tcpAddr.sin_family = AF_INET;
    tcpAddr.sin_addr.s_addr = inet_addr(ip);
    tcpAddr.sin_port =  htons(SERVER_PORT);
    
    rt_kprintf("[ec_link]Client[%d]: Connecting to %s:%d...\n", 
              client_id, ip, SERVER_PORT);

//    int opt = 1;
//    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in base_addr;
    rt_memset(&base_addr, 0, sizeof(struct sockaddr_in));
    base_addr.sin_family = AF_INET;
    base_addr.sin_port = htons(10010+sock);
    base_addr.sin_addr.s_addr = INADDR_ANY;//netdev_default->ip_addr.addr;
    rt_memset(&(base_addr.sin_zero), 0, sizeof(base_addr.sin_zero));

    if(bind(sock, (struct sockaddr*)&base_addr, sizeof(base_addr)) < 0)
    {
        rt_kprintf("fd %d bind fail!", sock);
        closesocket(sock);
        return -1;
    }
    socklen_t addr_len = sizeof(struct sockaddr_in);
    if (getsockname(sock, (struct sockaddr *)&base_addr, &addr_len) == -1)
    {
        rt_kprintf("getsockname error");
        closesocket(sock);
        return -1;
    }
    rt_kprintf("Get Local IP: %s, port: %d\n", inet_ntoa(base_addr.sin_addr), htons(base_addr.sin_port));
    // 发起连接
    int connect_ret = connect(sock, (struct sockaddr *)&tcpAddr,
                          sizeof(tcpAddr));
    
    if (connect_ret == 0) {
        rt_kprintf("[ec_link]Client[%d]: Connected immediately!\n", client_id);
        return sock;
    }
    bool ret = false;
    fd_set set;
    int saveError = errno;
    if (connect_ret < 0)
    {
        rt_kprintf("[ec_link][%d]open connect failed error=%d,strerror=%s\n", client_id,saveError,strerror(saveError));
        if (saveError == EINPROGRESS)
        {
            int error;
            int len = sizeof(int);
            FD_ZERO(&set);
            FD_SET(sock, &set);
            struct timeval tv;
            tv.tv_sec = 1;
            tv.tv_usec = 0;
            int retStatus = select(sock + 1, NULL, &set, NULL, &tv);
            if(retStatus > 0)
            {
                rt_kprintf("[ec_link]open select > 0\n");
                getsockopt(sock, SOL_SOCKET, SO_ERROR, &error, (socklen_t *)&len);
                if(error == 0)
                {
                    ret = true;
                }
            }
            else
            { //timeout or select error
                saveError = errno;
                rt_kprintf("open select error,retStatus:%d,saveError:%s\n",retStatus,strerror(saveError));
            }
        } else
        {

        }
    }else
    {
        ret = true;
    }

    if(!ret)
    {
        rt_kprintf("[ec_link]client[%d]open: failed to connect %d\n",client_id,errno);
    }else{
        rt_kprintf("[ec_link]client[%d]open: connect %s:%d success\n",client_id, ip, SERVER_PORT);
        return sock;
    }

    // 连接失败，关闭socket
    closesocket(sock);
    return -1;
}

// 关闭所有连接
static void close_all_clients(int *client_sockets,int num)
{
    rt_kprintf("[ec_link]\n=== Closing all connections ===\n");
    
    for (int i = 0; i < num; i++) {
        if (client_sockets[i] >= 0) {
            closesocket(client_sockets[i]);
            rt_kprintf("[ec_link]Client[%d]: Socket %d closed\n", i + 1, client_sockets[i]);
            client_sockets[i] = -1;
        }
    }
    
    rt_kprintf("[ec_link]All connections closed\n");
}


// 创建所有客户端连接（使用指定IP）
static void create_all_clients_with_ip(const char *ip,int *client_sockets,int num)
{
    rt_kprintf("[ec_link]=== Starting %d TCP Clients ===\n", num);
    rt_kprintf("[ec_link]Server: %s:%d\n\n", ip, SERVER_PORT);
    
    // 保存IP到全局变量
    strncpy(server_ip, ip, sizeof(server_ip) - 1);
    server_ip[sizeof(server_ip) - 1] = '\0';
    
    int success_count = 0;
    
    for (int i = 0; i < num; i++) {
        client_sockets[i] = connect_client(i + 1, ip);
        
        if (client_sockets[i] >= 0) {
            char buffer[128] = {0};
            snprintf(buffer,sizeof(buffer),"Client[%d]: Hello from RT-Thread!", client_sockets[i]);
            send(client_sockets[i], buffer, strlen(buffer), 0);
            success_count++;
        }
        
        // 每个连接间隔500ms
        rt_thread_mdelay(500);
    }
    
    rt_kprintf("[ec_link]=== Connection Summary ===\n");
    rt_kprintf("[ec_link]Server: %s:%d\n", ip, SERVER_PORT);
    rt_kprintf("[ec_link]Successful: %d/%d\n", success_count, num);
    
    // 显示连接状态
    rt_kprintf("[ec_link]Socket Status:\n");
    for (int i = 0; i < num; i++) {
        rt_kprintf("  Client[%d]: Socket %d %s\n", 
                  i + 1, 
                  client_sockets[i],
                  client_sockets[i] >= 0 ? "[Connected]" : "[Failed]");
    }
}

static void test_simple_connect_with_ip(void *parameter)
{
    char *server_ip = (char *)parameter;
    
    if (server_ip == NULL) {
        rt_kprintf("[ec_link]Error: Server IP is NULL\n");
        return;
    }

    int client_sockets[CLIENT_COUNT];
    
    while(1) {
        create_all_clients_with_ip(server_ip,client_sockets,CLIENT_COUNT);

        // 保持连接10秒，然后关闭
        rt_kprintf("[ec_link]=== Keeping connections for 10 seconds ===\n");
        rt_thread_mdelay(1000);

        close_all_clients(client_sockets,CLIENT_COUNT);
        rt_thread_mdelay(4000);
    }
    
    // 释放内存（如果是动态分配的）
    rt_free(server_ip);
}

void ec_tcp_test(int argc, char **argv)
{
    static uint8_t init_flag = 0;
    if (init_flag == 0)
    {
        init_flag = 1;
        // 分配内存保存 IP（每个线程独立副本）
        char *ip_copy = (char *)rt_malloc(16);
        if (ip_copy == NULL) {
            rt_kprintf("[auto_test] Failed to allocate memory for IP\n");
            return;
        }

        strncpy(ip_copy, DEFAULT_SERVER_IP, 15);
        ip_copy[15] = '\0';

        // 创建连接线程
        rt_thread_t tid = rt_thread_create(
            "tcp_conn",                     // 线程名（注意：不能重复，但 RT-Thread 允许同名）
            test_simple_connect_with_ip,    // 线程入口
            ip_copy,                        // 参数：IP 字符串
            2048,                           // 栈大小
            20,                             // 优先级
            5                               // 时间片
        );

        if (tid != RT_NULL) {
            rt_thread_startup(tid);
            rt_kprintf("[auto_test] Started new TCP test thread\n");
        } else {
            rt_kprintf("[auto_test] Failed to create thread\n");
            rt_free(ip_copy);
        }

        // 等待 10 秒
//        rt_thread_mdelay(10000);
    }
}
MSH_CMD_EXPORT(ec_tcp_test, ec tcp test);
