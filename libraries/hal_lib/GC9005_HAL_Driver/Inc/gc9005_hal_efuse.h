/**
  ******************************************************************************
  * @file    gc9005_hal_efuse.h
  * @author  GraphichinaSX Team
  * @version V1.0.0
  * @date    2022-10-08
  * @brief   This file contains all the functions prototypes for the EFUSE
  *          firmware library.
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __GC9005_HAL_EFUSE_H__
#define __GC9005_HAL_EFUSE_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <gc90xx_hal_def.h>

#ifdef HAL_EFUSE_MODULE_ENABLED

typedef struct
{
    __IO uint32_t data[32];
}EFuse_TypeDef;

#define GC_EFuse ((EFuse_TypeDef*)(0x40004000))

struct EFuse_InfoType
{
    uint8_t manufacture_id;
    uint8_t wafer_id;
    uint8_t reserved1;
    uint8_t lot_id_len;

    uint8_t lot_id[8];

    uint8_t die_x;
    uint8_t die_y;
    uint8_t version_soft;
    uint8_t machine_id;

    uint8_t year;
    uint8_t month;
    uint8_t day;
    uint8_t version_ic;

    uint8_t crc32[4];

    uint8_t fixed_val[2];
    uint8_t reserved2[2];
};


void HAL_EFuse_Write(EFuse_TypeDef *eFuse, uint32_t data,uint8_t addr);
uint32_t HAL_EFuse_Read(EFuse_TypeDef *eFuse, uint8_t addr);
void HAL_EFuse_ReadInfo(EFuse_TypeDef *eFuse, struct EFuse_InfoType *info);
const char* HAL_EFuse_ReadUUID32(void);
const char* HAL_EFuse_ReadUUID24(void);

#endif /* HAL_EFUSE_MODULE_ENABLED */
#ifdef __cplusplus
}
#endif
#endif /* __GC9005_HAL_EFUSE_H__ */
