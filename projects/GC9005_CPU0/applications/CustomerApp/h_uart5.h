#ifndef H_UART5_H
#define H_UART5_H

#include <stdint.h>
#include <rtthread.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 车辆三种工作模式 */
typedef enum
{
    CAR_MODE_UNKNOWN  = 0,
    CAR_MODE_COMFORT  = 1,   // 舒适 (0x01)
    CAR_MODE_STANDARD = 2,   // 标准 (0x02)
    CAR_MODE_SPORT    = 3    // 运动 (0x03)
} CarMode_t;

/* 初始化 UART5 (PB6=TX, PB7=RX) */
int UserUart5_Init(uint32_t baudrate);

/* 主任务循环调用的解析轮询函数：每 10ms 调一次 */
void UserUart5_Process(void);

/* 获取当前最新的模式 */
CarMode_t UserUart5_GetCurrMode(void);

#ifdef __cplusplus
}
#endif

#endif /* USER_UART5_H */