#ifndef H_UICAN_H
#define H_UICAN_H

#include <stdint.h>
#include <rtthread.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 创建 UserTask 前调用：设置默认值。 */
void CanTxApp_Init(void);

/* CAN 驱动启动成功后调用：允许周期发送。 */
void CanTxApp_Start(void);

/*
 * UI 写回时调用。
 *
 * RT_TRUE：该寄存器已由本模块处理。
 * RT_FALSE：交给其他业务处理。
 *
 * 当前由 UserTask 调用。
 */
rt_bool_t CanTxApp_HandleUiWrite(uint32_t reg_id,
                                uint32_t value);

/* UserTask 每轮调用一次。 */
void CanTxApp_Process(void);

#ifdef __cplusplus
}
#endif

#endif