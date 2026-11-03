#ifndef H_KEYAPP_H
#define H_KEYAPP_H

#include <rtthread.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 初始化按键业务模块（启动底层按键扫描并绑定本业务回调） */
rt_err_t KeyApp_Init(void);

void KeyApp_Poll(void);

#ifdef __cplusplus
}
#endif

#endif 