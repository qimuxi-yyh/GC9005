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


    void Keypress_Handle(uint8_t data);

#ifdef __cplusplus
}
#endif

#endif