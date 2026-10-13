#ifndef Pump_Control_H
#define Pump_Control_H

#include "h_can.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define PUMP_CONTROL_BUS CAN_BUS_0
    /* 初始化业务队列、状态和计时。 */
    rt_err_t Pump_Control_Init(void);

    /* CanTask调用：复制完整帧到业务队列，不能保存frame指针。 */
    int Pump_Control_PostCanRx(CanBus_t bus, const CanFrame_t *frame);

    /* UI写回回调调用：更新控制目标。 */
    void Pump_Control_HandleUiValue(uint32_t reg_id, uint32_t value);

    /* UserTask调用：处理接收报文、刷新UI、检查发送周期。 */
    void Pump_Control_Process(void);

#ifdef __cplusplus
}
#endif

#endif
