/**
  ******************************************************************************
  * @file    gc90xx_ll_gpio.h
  * @author  GraphichinaSX Team
  * @version V1.0.0
  * @date    2026-08-18
  * @brief   This file contains all the functions prototypes for the GPIO
  *          firmware library.
  ******************************************************************************
  */
#ifndef __GC90XX_LL_GPIO_H__

#define __GC90XX_LL_GPIO_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <gc90xx_hal_gpio.h>

#ifdef HAL_GPIO_MODULE_ENABLED

/** @defgroup GPIO_LL_PIN GPIO LL pin define
  * @brief  GPIO LL pin number, the value equals the pin register offset
  * @{
  */
#define LL_GPIO_PIN_0                 0U   /*!< Pin 0 selected */
#define LL_GPIO_PIN_1                 1U   /*!< Pin 1 selected */
#define LL_GPIO_PIN_2                 2U   /*!< Pin 2 selected */
#define LL_GPIO_PIN_3                 3U   /*!< Pin 3 selected */
#define LL_GPIO_PIN_4                 4U   /*!< Pin 4 selected */
#define LL_GPIO_PIN_5                 5U   /*!< Pin 5 selected */
#define LL_GPIO_PIN_6                 6U   /*!< Pin 6 selected */
#define LL_GPIO_PIN_7                 7U   /*!< Pin 7 selected */
#define LL_GPIO_PIN_8                 8U   /*!< Pin 8 selected */
#define LL_GPIO_PIN_9                 9U   /*!< Pin 9 selected */
#define LL_GPIO_PIN_10                10U  /*!< Pin 10 selected */
#define LL_GPIO_PIN_11                11U  /*!< Pin 11 selected */
#define LL_GPIO_PIN_12                12U  /*!< Pin 12 selected */
#define LL_GPIO_PIN_13                13U  /*!< Pin 13 selected */
#define LL_GPIO_PIN_14                14U  /*!< Pin 14 selected */
#define LL_GPIO_PIN_15                15U  /*!< Pin 15 selected */
#define LL_GPIO_PIN_16                16U  /*!< Pin 16 selected */
#define LL_GPIO_PIN_17                17U  /*!< Pin 17 selected */
#define LL_GPIO_PIN_18                18U  /*!< Pin 18 selected */
#define LL_GPIO_PIN_19                19U  /*!< Pin 19 selected */
#define LL_GPIO_PIN_20                20U  /*!< Pin 20 selected */
#define LL_GPIO_PIN_21                21U  /*!< Pin 21 selected */
#define LL_GPIO_PIN_22                22U  /*!< Pin 22 selected */
#define LL_GPIO_PIN_23                23U  /*!< Pin 23 selected */
#define LL_GPIO_PIN_24                24U  /*!< Pin 24 selected */
#define LL_GPIO_PIN_25                25U  /*!< Pin 25 selected */
#define LL_GPIO_PIN_26                26U  /*!< Pin 26 selected */
#define LL_GPIO_PIN_27                27U  /*!< Pin 27 selected */
#define LL_GPIO_PIN_28                28U  /*!< Pin 28 selected */
#define LL_GPIO_PIN_29                29U  /*!< Pin 29 selected */
#define LL_GPIO_PIN_30                30U  /*!< Pin 30 selected */
#define LL_GPIO_PIN_31                31U  /*!< Pin 31 selected */
/**
  * @}
  */

/** @defgroup GPIO_LL_Output_Type GPIO LL output type define
  * @brief  GPIO LL Output Type
  * @{
  */
#define LL_GPIO_OUTPUT_PUSHPULL        0x00000000U               /*!< Output Push-Pull */
#define LL_GPIO_OUTPUT_OPENDRAIN       GPIO_Px_OD                /*!< Output Open-Drain */
/**
  * @}
  */

/**
  * @brief  Get the pointer to the per-pin register of the specified GPIO pin.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @retval Pointer to the per-pin register word
  */
#define LL_GPIO_PIN_REG(GPIOx, Pin)   ((__IO uint32_t *)((uint32_t *)(GPIOx) + (Pin)))

/**
  * @brief  Initialize the specified GPIO pin.
  * @note   Only DIR/OD/Pull fields are modified; ST/SL/DS/ALTF are preserved.
  *         Interrupt enable is cleared and pending interrupt flag is cleared.
  *         GPIO_MODE_ANALOG is treated as GPIO_MODE_INPUT (legacy semantics).
  *         For GPIO_MODE_AF_PP / GPIO_MODE_AF_OD only direction and output type
  *         are configured; the alternate function is selected by LL_GPIO_SetALTF.
  *         GPIO_MODE_IT_* interrupt modes are not supported and must not be passed.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @param  Mode: operating mode, can be a value of @ref GPIO_mode_define
  * @param  Pull: Pull-up or Pull-Down activation, can be a value of @ref GPIO_pull_define
  * @retval None
  */
__STATIC_INLINE void LL_GPIO_Init(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Mode, uint32_t Pull)
{
    __IO uint32_t *Px = LL_GPIO_PIN_REG(GPIOx, Pin);
    uint32_t mode = (Mode == GPIO_MODE_ANALOG) ? GPIO_MODE_INPUT : (Mode & (GPIO_Px_DIR | GPIO_Px_OD));

    MODIFY_REG(*Px, (GPIO_Px_DIR | GPIO_Px_OD | GPIO_Px_PullDown | GPIO_Px_PullUp), (mode | Pull));
    CLEAR_BIT(*Px, GPIO_Px_IEn);
    SET_BIT(*Px, GPIO_Px_IClr);
}

/**
  * @brief  Deinitialize the specified GPIO pin: disable interrupt, clear pending
  *         interrupt flag, then set the pin to input mode.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @retval None
  */
__STATIC_INLINE void LL_GPIO_DeInit(GPIO_TypeDef *GPIOx, uint32_t Pin)
{
    __IO uint32_t *Px = LL_GPIO_PIN_REG(GPIOx, Pin);

    CLEAR_BIT(*Px, GPIO_Px_IEn);
    SET_BIT(*Px, GPIO_Px_IClr);
    SET_BIT(*Px, GPIO_Px_DIR);
}

/**
  * @brief  Set the direction of the specified GPIO pin.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @param  Dir: input or output, can be: GPIO_DIR_INPUT or GPIO_DIR_OUTPUT
  * @retval None
  */
__STATIC_INLINE void LL_GPIO_SetDir(GPIO_TypeDef *GPIOx, uint32_t Pin, GPIO_Dir Dir)
{
    __IO uint32_t *Px = LL_GPIO_PIN_REG(GPIOx, Pin);

    if (Dir == GPIO_DIR_INPUT)
    {
        SET_BIT(*Px, GPIO_Px_DIR);
    }
    else
    {
        CLEAR_BIT(*Px, GPIO_Px_DIR);
    }
}

/**
  * @brief  Set the output type of the specified GPIO pin.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @param  OutputType: can be LL_GPIO_OUTPUT_PUSHPULL or LL_GPIO_OUTPUT_OPENDRAIN
  * @retval None
  */
__STATIC_INLINE void LL_GPIO_SetOutputType(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t OutputType)
{
    __IO uint32_t *Px = LL_GPIO_PIN_REG(GPIOx, Pin);

    MODIFY_REG(*Px, GPIO_Px_OD, OutputType);
}

/**
  * @brief  Set the pull-up or pull-down of the specified GPIO pin.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @param  Pull: can be GPIO_NOPULL, GPIO_PULLUP or GPIO_PULLDOWN
  * @retval None
  */
__STATIC_INLINE void LL_GPIO_SetPull(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Pull)
{
    __IO uint32_t *Px = LL_GPIO_PIN_REG(GPIOx, Pin);

    MODIFY_REG(*Px, (GPIO_Px_PullDown | GPIO_Px_PullUp), Pull);
}

/**
  * @brief  Set the speed of the specified GPIO pin.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @param  Speed: can be GPIO_SPEED_FREQ_LOW or GPIO_SPEED_FREQ_HIGH
  * @retval None
  */
__STATIC_INLINE void LL_GPIO_SetSpeed(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Speed)
{
    __IO uint32_t *Px = LL_GPIO_PIN_REG(GPIOx, Pin);

    MODIFY_REG(*Px, GPIO_Px_SL, Speed);
}

/**
  * @brief  Set the driver strength of the specified GPIO pin.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @param  Drive: can be GPIO_DRIVER_STRENGTH_0 ~ GPIO_DRIVER_STRENGTH_3
  * @retval None
  */
__STATIC_INLINE void LL_GPIO_SetDrive(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t Drive)
{
    __IO uint32_t *Px = LL_GPIO_PIN_REG(GPIOx, Pin);

    MODIFY_REG(*Px, GPIO_Px_DS_Msk, Drive);
}

/**
  * @brief  Set the schmidt trigger of the specified GPIO pin.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @param  State: ENABLE or DISABLE
  * @retval None
  */
__STATIC_INLINE void LL_GPIO_SetSchmidtTrigger(GPIO_TypeDef *GPIOx, uint32_t Pin, FunctionalState State)
{
    __IO uint32_t *Px = LL_GPIO_PIN_REG(GPIOx, Pin);

    if (State != DISABLE)
    {
        SET_BIT(*Px, GPIO_Px_ST);
    }
    else
    {
        CLEAR_BIT(*Px, GPIO_Px_ST);
    }
}

/**
  * @brief  Set the alternate function of the specified GPIO pin.
  * @note   The ALTF field is 3-bit wide, GPIO_AF0 ~ GPIO_AF7 are valid.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @param  AFx: can be GPIO_AF0 ~ GPIO_AF7
  * @retval None
  */
__STATIC_INLINE void LL_GPIO_SetALTF(GPIO_TypeDef *GPIOx, uint32_t Pin, uint32_t AFx)
{
    __IO uint32_t *Px = LL_GPIO_PIN_REG(GPIOx, Pin);

    MODIFY_REG(*Px, GPIO_Px_ALTF_Msk, AFx);
}

/**
  * @brief  Get the alternate function of the specified GPIO pin.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @retval Alternate function field value of the pin
  */
__STATIC_INLINE uint32_t LL_GPIO_GetALTF(GPIO_TypeDef *GPIOx, uint32_t Pin)
{
    return (uint32_t)(READ_BIT(*LL_GPIO_PIN_REG(GPIOx, Pin), GPIO_Px_ALTF_Msk));
}

/**
  * @brief  Set the port-level MODE register (TTL/LVDS/CLK_SEL and other
  *         port-level special functions).
  * @note   This is NOT the per-pin mode configuration; for per-pin direction
  *         and output type use LL_GPIO_Init / LL_GPIO_SetDir / LL_GPIO_SetOutputType.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Mode: value to write to the port MODE register
  * @retval None
  */
__STATIC_INLINE void LL_GPIO_SetMode(GPIO_TypeDef *GPIOx, uint32_t Mode)
{
    GPIOx->MODE = Mode;
}

/**
  * @brief  Write data to the specified GPIO pin.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @param  PinState: GPIO_PIN_RESET or GPIO_PIN_SET
  * @retval None
  */
__STATIC_INLINE void LL_GPIO_WritePin(GPIO_TypeDef *GPIOx, uint32_t Pin, GPIO_PinState PinState)
{
    __IO uint32_t *Px = LL_GPIO_PIN_REG(GPIOx, Pin);

    if (PinState != GPIO_PIN_RESET)
    {
        SET_BIT(*Px, GPIO_Px_OUT);
    }
    else
    {
        CLEAR_BIT(*Px, GPIO_Px_OUT);
    }
}

/**
  * @brief  Read data from the specified GPIO pin.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @retval input status of gpio pin: GPIO_PIN_SET or GPIO_PIN_RESET
  */
__STATIC_INLINE GPIO_PinState LL_GPIO_ReadPin(GPIO_TypeDef *GPIOx, uint32_t Pin)
{
    return ((READ_BIT(*LL_GPIO_PIN_REG(GPIOx, Pin), GPIO_Px_IN) != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/**
  * @brief  Toggle output to the specified GPIO pin.
  * @param  GPIOx: GPIOx(x=A,B,C,D)
  * @param  Pin: Select GPIO Pin to be operated
  *        This parameter can be: LL_GPIO_PIN_0 ~ LL_GPIO_PIN_31.
  * @retval None
  */
__STATIC_INLINE void LL_GPIO_TogglePin(GPIO_TypeDef *GPIOx, uint32_t Pin)
{
    *LL_GPIO_PIN_REG(GPIOx, Pin) ^= GPIO_Px_OUT;
}

#endif /* HAL_GPIO_MODULE_ENABLED */
#ifdef __cplusplus
}
#endif
#endif /* __GC90XX_LL_GPIO_H__ */
