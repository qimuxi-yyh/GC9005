#ifndef H_KEY_H
#define H_KEY_H


#include <stdint.h>
#include <stdbool.h>
#include <rtthread.h>

#ifdef __cplusplus
extern "C"
{
#endif


/*==================================================================
 * 2. 按键 ID 编号 (0 ~ 14)
 *==================================================================*/
typedef enum
{
    KEY_ID_0  = 0,   /* 第0行 第0列 */
    KEY_ID_1  = 1,   /* 第0行 第1列 */
    KEY_ID_2  = 2,   /* 第0行 第2列 */
    KEY_ID_3  = 3,   /* 第0行 第3列 */
    KEY_ID_4  = 4,   /* 第0行 第4列 */
    KEY_ID_5  = 5,   /* 第1行 第0列 */
    KEY_ID_6  = 6,   /* 第1行 第1列 */
    KEY_ID_7  = 7,   /* 第1行 第2列 */
    KEY_ID_8  = 8,   /* 第1行 第3列 */
    KEY_ID_9  = 9,   /* 第1行 第4列 */
    KEY_ID_10 = 10,  /* 第2行 第0列 */
    KEY_ID_11 = 11,  /* 第2行 第1列 */
    KEY_ID_12 = 12,  /* 第2行 第2列 */
    KEY_ID_13 = 13,  /* 第2行 第3列 */
    KEY_ID_14 = 14   /* 第2行 第4列 */
} KeyId_t;


typedef enum
{
    KEY_EVENT_NONE = 0,
    KEY_EVENT_DOWN,      /* 刚刚按下（消抖确认后触发，适合响应要求极快的场景） */
    KEY_EVENT_UP,        /* 刚刚松开（用于短按结束或长按结束） */
    KEY_EVENT_SHORT,     /* 短按（按下时间 < 阈值，松开时触发） */
    KEY_EVENT_LONG,      /* 长按（按住持续超过例如 1000ms 触发一次） */
    KEY_EVENT_REPEAT     /* 连发（长按不松手时，每隔 200ms 连续触发，适合音量/翻页） */
} KeyEvent_t;

typedef struct
{
    uint8_t key_id;      /* 按键编号：0 ~ 14 */
    uint8_t event;       /* 事件类型：KeyEvent_t */
} KeyMsg_t;


rt_err_t Key_TaskInit(void);

uint8_t Key_GetMsg(KeyMsg_t *msg);

#ifdef __cplusplus
}
#endif

#endif
