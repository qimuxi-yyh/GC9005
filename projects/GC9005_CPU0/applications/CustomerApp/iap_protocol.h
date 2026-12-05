#ifndef __IAP_PROTOCOL_H
#define __IAP_PROTOCOL_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ==================== 公共基础参数 ==================== */

#define IAP_BLOCK_SIZE              2048U           /* 块大小：严格对齐从机 2KB Flash 页 */
#define IAP_APP_MAX_SIZE            (512U * 1024U)  /* 从机 App 最大允许尺寸（可按从机实际 Flash 调整） */


/* CANFD 帧长（严格对应 CANFD 合法 DLC：16B 与 64B） */
#define IAP_CANFD_CMD_LEN           16U             /* 0x700 控制命令帧长度 */
#define IAP_CANFD_ACK_LEN           16U             /* 0x702 应答状态帧长度 */
#define IAP_CANFD_DATA_LEN          64U             /* 0x701 固件数据帧长度 */
#define IAP_CANFD_DATA_HDR_LEN      4U              /* 数据帧头：seq(1) + valid_len(1) + block_idx(2) */
#define IAP_CANFD_DATA_PAYLOAD      (IAP_CANFD_DATA_LEN - IAP_CANFD_DATA_HDR_LEN) /* 每帧 60B 有效数据 */
#define IAP_MAX_FRAMES_PER_BLOCK    ((IAP_BLOCK_SIZE + IAP_CANFD_DATA_PAYLOAD - 1U) / IAP_CANFD_DATA_PAYLOAD) /* 35 帧 */


/* 默认目标从机 ID（0 表示通配不校验） */
#define IAP_TARGET_ID_ANY           0x00000000U
#define IAP_TARGET_ID_DEFAULT       0x00000001U

/* ==================== CANFD 标准 11-bit ID（三 ID 分离） ==================== */
#define IAP_CAN_ID_CMD              0x700U          /* 主 -> 从：控制命令帧（16B） */
#define IAP_CAN_ID_DATA             0x701U          /* 主 -> 从：固件数据帧（64B） */
#define IAP_CAN_ID_ACK              0x702U          /* 从 -> 主：应答状态帧（16B） */


/* 进入 Boot 安全魔数*/
#define IAP_ENTER_BOOT_MAGIC_0      0x55U
#define IAP_ENTER_BOOT_MAGIC_1      0xAAU
#define IAP_ENTER_BOOT_MAGIC_2      0x5AU
#define IAP_ENTER_BOOT_MAGIC_3      0xA5U

/* ==================== .ota 打包文件头定义（32 字节小端） ==================== */
#define IAP_OTA_MAGIC               0x41544F47U     /* "GOTA" 小端序 */
#define IAP_OTA_HDR_VER             1U
#define IAP_OTA_HDR_SIZE            32U






#ifdef __cplusplus
}
#endif

#endif
