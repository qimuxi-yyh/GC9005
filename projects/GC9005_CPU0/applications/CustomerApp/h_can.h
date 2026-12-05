#ifndef H_CAN_H
#define H_CAN_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <rtthread.h>

#define CAN_MAX_DATA_LEN 64

typedef enum
{
    CAN_BUS_0 = 0,
    CAN_BUS_1,
    CAN_BUS_COUNT
} CanBus_t;

typedef struct
{
    uint32_t id;
    uint8_t is_extended;
    uint8_t is_remote;
    uint8_t is_fd;
    uint8_t brs;
    uint8_t length; /* 实际数据字节数，不是CAN控制器的DLC编码 */
    uint8_t data[CAN_MAX_DATA_LEN];
} CanFrame_t;

/* 初始化两路CANFD硬件、共享队列并启动一个CanTask。 */
rt_err_t Can_TaskInit(void);

/*
    * 异步发送一帧报文。
    * 返回0表示报文已进入发送队列，不代表硬件已经发送完成。
    */
int Can_Send(CanBus_t bus, const CanFrame_t *frame);

/*
    * 带超时的发送入队接口（适合 OTA 连续发数据帧）。
    * timeout_ms: 队列满时最多等待的毫秒数（0 表示不等待，与 Can_Send 一致）。
    * 返回 0 表示成功入队，-1 表示失败或超时。
    */
int Can_SendWait(CanBus_t bus, const CanFrame_t *frame, rt_int32_t timeout_ms);

typedef int (*CanRxHandler_t)(CanBus_t bus, const CanFrame_t *frame);

/* 注册接收分发回调（第 3 步 OTA 模块启动时注册） */
void Can_RegisterRxHandler(CanRxHandler_t handler);

void Keypress_Handle(uint8_t data);

#ifdef __cplusplus
}
#endif

#endif