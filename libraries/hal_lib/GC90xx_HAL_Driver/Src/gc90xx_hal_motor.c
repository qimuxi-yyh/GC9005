/*
 * Copyright (c) 2022-2050, GraphichinaSX Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-09-03     huyt         V1.0.1
 */
#include <gc90xx_hal.h>

#ifdef HAL_MOTOR_MODULE_ENABLED
void HAL_MOTOR_StructInit(MOTOR_HandleTypeDef *hmotor)
{
    assert_param(hmotor != NULL);
    hmotor->Init.dith = MOTOR_DISABLE;
    hmotor->Init.fast = MOTOR_RESOLUTION_11bits;
    hmotor->Init.pres = MOTOR_Prescale_8;
    hmotor->Init.period_cnt = MOTOR_PERIOD_CNT_MAX;
    for (int i = 0; i < sizeof(hmotor->Init.ch_config) / sizeof(hmotor->Init.ch_config[0]); ++i) {
        hmotor->Init.ch_config[i].duty = MOTOR_PERIOD_CNT_MAX/2;
        hmotor->Init.ch_config[i].outputMode = MOTOR_Full_H_Bridge;
        hmotor->Init.ch_config[i].alignMode = MOTOR_Align_Left;
        hmotor->Init.ch_config[i].delay = 0;
    }
}

void HAL_MOTOR_Init(MOTOR_HandleTypeDef *hmotor)
{
    assert_param(IS_MOTOR_INSTANCE(hmotor->Instance));
    assert_param(IS_MOTOR_PERIOD(hmotor->Init.period_cnt));
    assert_param(IS_MOTOR_PRESCALE(hmotor->Init.pres));
#if USE_HAL_MOTOR_REGISTER_CALLBACKS == 1
    if (hmotor->State == HAL_MOTOR_STATE_RESET)
    {
        hmotor->MspDeInitCallback = HAL_MOTOR_MspDeInit;
        if (hmotor->MspInitCallback == NULL)
        {
            hmotor->MspInitCallback = HAL_MOTOR_MspInit; /* Legacy weak MspInit */
        }
        /* Init the low level hardware: CLOCK, NVIC */
        hmotor->MspInitCallback(hmotor);
    }
#else
    if (hmotor->State == HAL_MOTOR_STATE_RESET)
    {
        /* Init the low level hardware: CLOCK, NVIC */
        HAL_MOTOR_MspInit(hmotor);
    }
#endif /* (USE_HAL_MOTOR_REGISTER_CALLBACKS) */

    uint32_t tempreg = hmotor->Instance->CR.value_u32;

    ((union _MOTOR_CR *)&tempreg)->bits.MCTOIF = 1;
//    ((union _MOTOR_CR *)&tempreg)->bits.MCTOIE = 1;
    ((union _MOTOR_CR *)&tempreg)->bits.DITH = hmotor->Init.dith;
    ((union _MOTOR_CR *)&tempreg)->bits.FAST = hmotor->Init.fast;
    ((union _MOTOR_CR *)&tempreg)->bits.MCPRE = hmotor->Init.pres;
    ((union _MOTOR_CR *)&tempreg)->bits.Period = hmotor->Init.period_cnt;
    hmotor->Instance->CR.value_u32 = tempreg;

    HAL_MOTOR_ChConfig(hmotor, MOTOR_CHANNEL_ALL, hmotor->Init.ch_config);
    hmotor->State = HAL_MOTOR_STATE_READY;
}

void HAL_MOTOR_SetPrescale(MOTOR_HandleTypeDef *hmotor, enum _motor_prescale pres)
{
    assert_param(IS_MOTOR_INSTANCE(hmotor->Instance));
    assert_param(IS_MOTOR_PRESCALE(pres));

    hmotor->Init.pres = pres;
    uint32_t tempreg = hmotor->Instance->CR.value_u32;
    ((union _MOTOR_CR *)&tempreg)->bits.MCPRE = pres;
    hmotor->Instance->CR.value_u32 = tempreg;
}

void HAL_MOTOR_SetPeriod(MOTOR_HandleTypeDef *hmotor, uint16_t period)
{
    assert_param(IS_MOTOR_INSTANCE(hmotor->Instance));
    assert_param(IS_MOTOR_PERIOD(period));

    hmotor->Init.period_cnt = period;
    uint32_t tempreg = hmotor->Instance->CR.value_u32;
    ((union _MOTOR_CR *)&tempreg)->bits.Period = period;
    hmotor->Instance->CR.value_u32 = tempreg;
}

void HAL_MOTOR_ChConfig(MOTOR_HandleTypeDef *hmotor, uint32_t ch_config, struct motor_ch_config *config)
{
    assert_param(IS_MOTOR_INSTANCE(hmotor->Instance));
    union _MOTOR_CCR temp_ccr;
    union _MOTOR_CHDCR temp_chdcr;
    uint32_t tempreg = 0;
    temp_ccr.value_u64 = hmotor->Instance->CCR.value_u64;
    temp_chdcr.DCR0 = hmotor->Instance->CHDCR.DCR0;
    temp_chdcr.DCR2 = hmotor->Instance->CHDCR.DCR2;
    temp_chdcr.DCR4 = hmotor->Instance->CHDCR.DCR4;
    temp_chdcr.DCR6 = hmotor->Instance->CHDCR.DCR6;
    for (int i = 0; i < MOTOR_CHANNEL_COUNT_MAX; ++i) {
        if((ch_config >> i) & 0x1)
        {
            temp_ccr.ch[i].CD   = config[i].delay;
            temp_ccr.ch[i].MCAM = config[i].alignMode;
            temp_ccr.ch[i].MCOM = config[i].outputMode;
            tempreg = hmotor->Instance->CR.value_u32;
            if(((union _MOTOR_CR *)&tempreg)->bits.FAST)
            {
                tempreg = config[i].duty << 6;
                temp_chdcr.CH[i].DUTY = tempreg & 0x7F00;
            }
            else {
                temp_chdcr.CH[i].DUTY = config[i].duty;
            }


            hmotor->Init.ch_config[i].delay      = config[i].delay;
            hmotor->Init.ch_config[i].alignMode  = config[i].alignMode;
            hmotor->Init.ch_config[i].outputMode = config[i].outputMode;
            hmotor->Init.ch_config[i].duty       = config[i].duty;
        }
    }
    hmotor->Instance->CHDCR.DCR0 = temp_chdcr.DCR0;
    hmotor->Instance->CHDCR.DCR2 = temp_chdcr.DCR2;
    hmotor->Instance->CHDCR.DCR4 = temp_chdcr.DCR4;
    hmotor->Instance->CHDCR.DCR6 = temp_chdcr.DCR6;
    hmotor->Instance->CCR.value_u64 = temp_ccr.value_u64;
}

void HAL_MOTOR_IT_ENABLE(MOTOR_HandleTypeDef *hmotor)
{
    assert_param(IS_MOTOR_INSTANCE(hmotor->Instance));
    uint32_t tempreg = hmotor->Instance->CR.value_u32;
    ((union _MOTOR_CR *)&tempreg)->bits.MCTOIE = 1;
    hmotor->Instance->CR.value_u32 = tempreg;
}
void HAL_MOTOR_IT_DISABLE(MOTOR_HandleTypeDef *hmotor)
{
    assert_param(IS_MOTOR_INSTANCE(hmotor->Instance));
    uint32_t tempreg = hmotor->Instance->CR.value_u32;
    ((union _MOTOR_CR *)&tempreg)->bits.MCTOIE = 0;
    hmotor->Instance->CR.value_u32 = tempreg;
}
void HAL_MOTOR_IT_FLAG_CLEAR(MOTOR_HandleTypeDef *hmotor)
{
    assert_param(IS_MOTOR_INSTANCE(hmotor->Instance));
    uint32_t tempreg = hmotor->Instance->CR.value_u32;
    ((union _MOTOR_CR *)&tempreg)->bits.MCTOIF = 1;
    hmotor->Instance->CR.value_u32 = tempreg;
}
uint32_t HAL_MOTOR_GET_IT_FLAG(MOTOR_HandleTypeDef *hmotor)
{
    assert_param(IS_MOTOR_INSTANCE(hmotor->Instance));
    uint32_t tempreg = hmotor->Instance->CR.value_u32;
    return ((union _MOTOR_CR *)&tempreg)->bits.MCTOIF;
}

void HAL_MOTOR_IRQHandler(MOTOR_HandleTypeDef *hmotor)
{
    uint32_t tempreg = hmotor->Instance->CR.value_u32;
    if(((union _MOTOR_CR *)&tempreg)->bits.MCTOIF)
    {
        HAL_MOTOR_IT_FLAG_CLEAR(hmotor);
#if(defined USE_HAL_MOTOR_REGISTER_CALLBACKS &&  USE_HAL_MOTOR_REGISTER_CALLBACKS == 1)
        if(hmotor->OverflowCallback)
        {
            hmotor->OverflowCallback(hmotor);
        } else {
            HAL_MOTOR_OverflowCallback(hmotor);
        }
#else
        HAL_MOTOR_OverflowCallback(hmotor);
#endif /* USE_HAL_MOTOR_REGISTER_CALLBACKS */
    }
}
#if(defined USE_HAL_MOTOR_REGISTER_CALLBACKS &&  USE_HAL_MOTOR_REGISTER_CALLBACKS == 1)
HAL_StatusTypeDef HAL_MOTOR_RegisterCallback(MOTOR_HandleTypeDef *hmotor, HAL_MOTOR_CallbackIDTypeDef CallbackID, void (* pCallback)(MOTOR_HandleTypeDef *_hmotor))
{
    assert_param(IS_MOTOR_INSTANCE(hmotor->Instance));
    HAL_StatusTypeDef status = HAL_OK;
    if (pCallback == NULL)
    {
        /* Update the error code */
        hmotor->ErrorCode |= HAL_MOTOR_ERROR_INVALID_CALLBACK;
        return HAL_ERROR;
    }
    if (hmotor->State == HAL_MOTOR_STATE_READY)
    {
        switch (CallbackID)
        {
        case HAL_MOTOR_OVERFLOW_CB_ID :
            hmotor->OverflowCallback = pCallback;
            break;
        default :
            /* Update the error code */
            hmotor->ErrorCode |= HAL_MOTOR_ERROR_INVALID_CALLBACK;
            /* Return error status */
            status =  HAL_ERROR;
            break;
        }
    }
    else if (hmotor->State == HAL_MOTOR_STATE_RESET)
    {
        switch (CallbackID)
        {
        case HAL_MOTOR_MSPINIT_CB_ID :
            hmotor->MspInitCallback = pCallback;
            break;
        case HAL_MOTOR_MSPDEINIT_CB_ID :
            hmotor->MspDeInitCallback = pCallback;
            break;
        default :
            /* Update the error code */
            hmotor->ErrorCode |= HAL_MOTOR_ERROR_INVALID_CALLBACK;
            /* Return error status */
            status =  HAL_ERROR;
            break;
        }
    }
    else
    {
        /* Update the error code */
        hmotor->ErrorCode |= HAL_MOTOR_ERROR_INVALID_CALLBACK;
        /* Return error status */
        status =  HAL_ERROR;
    }
    return status;
}
HAL_StatusTypeDef HAL_MOTOR_UnRegisterCallback(MOTOR_HandleTypeDef *hmotor, HAL_MOTOR_CallbackIDTypeDef CallbackID)
{
    assert_param(IS_MOTOR_INSTANCE(hmotor->Instance));
    HAL_StatusTypeDef status = HAL_OK;
    if (hmotor->State == HAL_MOTOR_STATE_READY)
    {
        switch (CallbackID)
        {
        case HAL_MOTOR_OVERFLOW_CB_ID :
            hmotor->OverflowCallback = HAL_MOTOR_OverflowCallback;
            break;
        case HAL_MOTOR_MSPINIT_CB_ID :
            hmotor->MspInitCallback = HAL_MOTOR_MspInit;
            break;
        case HAL_MOTOR_MSPDEINIT_CB_ID :
            hmotor->MspDeInitCallback = HAL_MOTOR_MspDeInit;
            break;
        default :
            /* Update the error code */
            hmotor->ErrorCode |= HAL_MOTOR_ERROR_INVALID_CALLBACK;
            /* Return error status */
            status =  HAL_ERROR;
            break;
        }
    }
    else if (hmotor->State == HAL_MOTOR_STATE_RESET)
    {
        switch (CallbackID)
        {
        case HAL_MOTOR_MSPINIT_CB_ID :
            hmotor->MspInitCallback = HAL_MOTOR_MspInit;
            break;
        case HAL_MOTOR_MSPDEINIT_CB_ID :
            hmotor->MspDeInitCallback = HAL_MOTOR_MspDeInit;
            break;
        default :
            /* Update the error code */
            hmotor->ErrorCode |= HAL_MOTOR_ERROR_INVALID_CALLBACK;
            /* Return error status */
            status =  HAL_ERROR;
            break;
        }
    }
    else
    {
        /* Update the error code */
        hmotor->ErrorCode |= HAL_MOTOR_ERROR_INVALID_CALLBACK;
        /* Return error status */
        status =  HAL_ERROR;
    }
    return status;
}
#endif /* USE_HAL_MOTOR_REGISTER_CALLBACKS */
__WEAK void HAL_MOTOR_OverflowCallback(MOTOR_HandleTypeDef *hmotor)
{
    UNUSED(hmotor);
}
__WEAK void HAL_MOTOR_MspInit(MOTOR_HandleTypeDef *hmotor)
{
    UNUSED(hmotor);
}
__WEAK void HAL_MOTOR_MspDeInit(MOTOR_HandleTypeDef *hmotor)
{
    UNUSED(hmotor);
}
#endif /* HAL_MOTOR_MODULE_ENABLED */
