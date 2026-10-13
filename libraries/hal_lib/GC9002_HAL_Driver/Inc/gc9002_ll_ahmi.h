/**
  ******************************************************************************
  * @file    gc9002_ll_ahmi.h
  * @author  GraphichinaSX Team
  * @version V1.0.0
  * @date    2023-1-6
  * @brief   This file contains all the functions prototypes for the AHMI
  *          firmware library.
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __GC9002_LL_AHMI_H__
#define __GC9002_LL_AHMI_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "gc90xx_hal_def.h"

#ifdef HAL_AHMI_MODULE_ENABLED

#define __AHMI_GET_IT_STATUS(_STATUS_)          ((AHMI->INTERRUPT & (_STATUS_)) != RESET)
#define __AHMI_CLEAR_IT_STATUS(_STATUS_)        CLEAR_BIT(AHMI->INTERRUPT, (_STATUS_))
#define __AHMI_IT_ENABLE(_IT_)                  SET_BIT(AHMI->IMR.reg_u32val, ((_IT_)))
#define __AHMI_IT_DISABLE(_IT_)                 CLEAR_BIT(AHMI->IMR.reg_u32val, ((_IT_)))
#define __AHMI_WAIT_DRAW_DONE()					while(AHMI->SR.bit.DrawDone == 0)

struct __AHMI_InitTypeDef;

void AHMI_StructInit(struct __AHMI_InitTypeDef *AHMI_InitStruct);
void AHMI_Init(struct __AHMI_InitTypeDef *AHMI_InitStruct);
void AHMI_Config(void);
void AHMI_TileBox(uint8_t XStart, uint8_t YStart, uint8_t XEnd, uint8_t YEnd);
void AHMI_SetFrameSize(uint16_t Width, uint16_t Height);
void AHMI_SetRot(uint32_t Rotation);
void AHMI_SetFBAdress(uint32_t FBAdress);
void AHMI_SetOutputFormat(uint32_t format);
void AHMI_Reset(void);
void GPE_Cmd(FunctionalState NewState);
void AHMI_SetTimeout(uint32_t width, uint32_t height);

#endif /* HAL_AHMI_MODULE_ENABLED */
#ifdef __cplusplus
}
#endif
#endif /* __GC9002_LL_AHMI_H__ */