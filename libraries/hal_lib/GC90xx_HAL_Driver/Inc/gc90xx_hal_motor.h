/**
  ******************************************************************************
  * @file    gc90xx_hal_motor.h
  * @author  GraphichinaSX Team
  * @version V1.0.0
  * @date    2025-09-05
  * @brief   This file contains all the functions prototypes for the Step Motor
  *          firmware library.
  *******************************************************************************/
#ifndef __GC90XX_HAL_MOTOR_H__
#define __GC90XX_HAL_MOTOR_H__

#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "gc90xx_hal_def.h"

#ifdef HAL_MOTOR_MODULE_ENABLED

/**
  * @brief  HAL State structures definition
  */
typedef enum
{
    HAL_MOTOR_STATE_RESET             = 0x00U,  /*!< MOTOR not yet initialized or disabled */
    HAL_MOTOR_STATE_READY             = 0x01U,  /*!< MOTOR initialized and ready for use   */
    HAL_MOTOR_STATE_BUSY              = 0x02U,  /*!< MOTOR process is ongoing              */
    HAL_MOTOR_STATE_TIMEOUT           = 0x06U,  /*!< MOTOR Timeout state                   */
    HAL_MOTOR_STATE_ERROR             = 0x0AU   /*!< MOTOR error state                     */
}HAL_MOTOR_StateTypeDef;

/**
  * @brief  MOTOR Init Structure definition
  */
struct motor_ch_config{
    uint32_t delay      : 2;
    uint32_t alignMode  : 2;
    uint32_t outputMode : 2;
    uint32_t            : 2;
    uint32_t duty       : 11;
    uint32_t            : 13;
};
typedef struct
{
    uint32_t dith       : 1;   /*!< If dith=1, period is half of dith=0 */
    uint32_t fast       : 1;   /*!< If fast=1, duty is 7bits, else duty is 11bits */
    uint32_t pres       : 2;   /*!< 00:fBus  01:fBus/2  10:fBus/4  11:fBus/8 */
    uint32_t            : 4;
    uint32_t period_cnt : 11;  /*!< 1/fTC*period_cnt */
    uint32_t            : 13;
    struct motor_ch_config ch_config[8];
}MOTOR_InitTypeDef;
typedef struct __MOTOR_HandleTypeDef
{
    MOTOR_TypeDef                 *Instance;                        /*!< MOTOR registers base address */
    MOTOR_InitTypeDef             Init;                             /*!< MOTOR required parameters */
    HAL_LockTypeDef               Lock;                             /*!< MOTOR locking object */
    __IO HAL_MOTOR_StateTypeDef   State;                            /*!< MOTOR communication state */
    __IO uint32_t                 ErrorCode;
#if USE_HAL_MOTOR_REGISTER_CALLBACKS == 1
    void (* OverflowCallback)(struct __MOTOR_HandleTypeDef *hmotor);  /*!< MOTOR Overflow callback      */
    void (* MspInitCallback)(struct __MOTOR_HandleTypeDef *hmotor);   /*!< MOTOR Msp Init callback      */
    void (* MspDeInitCallback)(struct __MOTOR_HandleTypeDef *hmotor); /*!< MOTOR Msp DeInit callback    */
#endif /* (USE_HAL_MOTOR_REGISTER_CALLBACKS) */
}MOTOR_HandleTypeDef;

enum _motor_en{
    MOTOR_DISABLE = 0,
    MOTOR_ENABLE,
};
enum _motor_resolution{
    MOTOR_RESOLUTION_11bits = 0,
    MOTOR_RESOLUTION_7bits,
};

enum _motor_output_mode{
    MOTOR_Half_H_Bridge_M = 0,
    MOTOR_Half_H_Bridge_P,
    MOTOR_Full_H_Bridge,
    MOTOR_Dual_Full_H_Bridge,
};

enum _motor_align_mode{
    MOTOR_Align_Disable = 0,
    MOTOR_Align_Left,
    MOTOR_Align_Right,
    MOTOR_Align_Center,
};

enum _motor_prescale{
    MOTOR_Prescale_0 = 0,
    MOTOR_Prescale_2,
    MOTOR_Prescale_4,
    MOTOR_Prescale_8,
};
#define MOTOR_PERIOD_CNT_MAX    (0x7FFUL)

#define IS_MOTOR_PRESCALE(_PRESCALE_) (((_PRESCALE_) == MOTOR_Prescale_0) || \
                                       ((_PRESCALE_) == MOTOR_Prescale_2) || \
                                       ((_PRESCALE_) == MOTOR_Prescale_4) || \
                                       ((_PRESCALE_) == MOTOR_Prescale_8))
#define IS_MOTOR_PERIOD(_PERIOD_)     ((_PERIOD_) <= MOTOR_PERIOD_CNT_MAX)

#define MOTOR_CHANNEL_COUNT_MAX                         (8)
#define MOTOR_CHANNEL_0                                 (0x01UL)
#define MOTOR_CHANNEL_1                                 (0x02UL)
#define MOTOR_CHANNEL_2                                 (0x04UL)
#define MOTOR_CHANNEL_3                                 (0x08UL)
#define MOTOR_CHANNEL_4                                 (0x10UL)
#define MOTOR_CHANNEL_5                                 (0x20UL)
#define MOTOR_CHANNEL_6                                 (0x40UL)
#define MOTOR_CHANNEL_7                                 (0x80UL)
#define MOTOR_CHANNEL_ALL                               (0xFFUL)

#define MOTOR_CHANNEL_DELAY_0_PWM                       (0x00)
#define MOTOR_CHANNEL_DELAY_1_PWM                       (0x01)
#define MOTOR_CHANNEL_DELAY_2_PWM                       (0x02)
#define MOTOR_CHANNEL_DELAY_3_PWM                       (0x03)
#define MOTOR_CHANNEL_ALIGNING_DISABLE                  (0x00)
#define MOTOR_CHANNEL_ALIGNING_LEFT                     (0x01)
#define MOTOR_CHANNEL_ALIGNING_RIGHT                    (0x02)
#define MOTOR_CHANNEL_ALIGNING_CENTRE                   (0x03)

#if(defined USE_HAL_MOTOR_REGISTER_CALLBACKS &&  USE_HAL_MOTOR_REGISTER_CALLBACKS == 1)
#define HAL_MOTOR_ERROR_INVALID_CALLBACK (0x00000001U) /*!< Invalid Callback error                               */
#endif /* USE_HAL_MOTOR_REGISTER_CALLBACKS */


#if(defined USE_HAL_MOTOR_REGISTER_CALLBACKS &&  USE_HAL_MOTOR_REGISTER_CALLBACKS == 1)
/**
  * @brief  HAL MOTOR common Callback ID enumeration definition
  */
typedef enum
{
    HAL_MOTOR_OVERFLOW_CB_ID = 0x01U,     /*!< MOTOR OverFlow callback ID                   */
    HAL_MOTOR_MSPINIT_CB_ID   = 0x02U,    /*!< MOTOR MspInit callback ID                    */
    HAL_MOTOR_MSPDEINIT_CB_ID = 0x03U,    /*!< MOTOR MspDeInit callback ID                  */
} HAL_MOTOR_CallbackIDTypeDef;

/**
  * @brief  HAL MOTOR Callback pointer definition
  */
typedef  void (*pMOTOR_CallbackTypeDef)(MOTOR_HandleTypeDef *hmotor); /*!< pointer to a MOTOR callback function   */

HAL_StatusTypeDef HAL_MOTOR_RegisterCallback(MOTOR_HandleTypeDef *hmotor, HAL_MOTOR_CallbackIDTypeDef CallbackID, void (* pCallback)(MOTOR_HandleTypeDef *_hmotor));
HAL_StatusTypeDef HAL_MOTOR_UnRegisterCallback(MOTOR_HandleTypeDef *hmotor, HAL_MOTOR_CallbackIDTypeDef CallbackID);
#endif /* USE_HAL_MOTOR_REGISTER_CALLBACKS */

void HAL_MOTOR_StructInit(MOTOR_HandleTypeDef *hmotor);
void HAL_MOTOR_Init(MOTOR_HandleTypeDef *hmotor);

void HAL_MOTOR_ChConfig(MOTOR_HandleTypeDef *hmotor, uint32_t ch, struct motor_ch_config *config);
void HAL_MOTOR_SetPrescale(MOTOR_HandleTypeDef *hmotor, enum _motor_prescale pres);
void HAL_MOTOR_SetPeriod(MOTOR_HandleTypeDef *hmotor, uint16_t period);

/* Interrupts management ******************************************************/
void HAL_MOTOR_IRQHandler(MOTOR_HandleTypeDef *hmotor);

void HAL_MOTOR_IT_ENABLE(MOTOR_HandleTypeDef *hmotor);
void HAL_MOTOR_IT_DISABLE(MOTOR_HandleTypeDef *hmotor);
void HAL_MOTOR_IT_FLAG_CLEAR(MOTOR_HandleTypeDef *hmotor);
uint32_t HAL_MOTOR_GET_IT_FLAG(MOTOR_HandleTypeDef *hmotor);

void HAL_MOTOR_OverflowCallback(MOTOR_HandleTypeDef *hmotor);
void HAL_MOTOR_MspInit(MOTOR_HandleTypeDef *hmotor);
void HAL_MOTOR_MspDeInit(MOTOR_HandleTypeDef *hmotor);


#endif /* HAL_MOTOR_MODULE_ENABLED */

#ifdef __cplusplus
}
#endif

#endif /* __GC90XX_HAL_MOTOR_H__ */
