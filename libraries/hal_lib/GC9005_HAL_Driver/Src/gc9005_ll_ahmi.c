/**
  ******************************************************************************
  * @file    gc90x_AHMI.c
  * @author  MCD Application Team
  * @version V3.5.0
  * @date    11-March-2011
  * @brief   This file provides all the LL_AHMI firmware functions.
  ******************************************************************************
  * @attention
  *
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, STMICROELECTRONICS SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTIAL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include <gc90xx_hal.h>

#ifdef HAL_AHMI_MODULE_ENABLED
/** @addtogroup GC90x_StdPeriph_Driver
  * @{
  */

/** @defgroup LL_AHMI 
  * @brief LL_AHMI driver modules
  * @{
  */

/** @defgroup AHMI_Private_Defines
  * @{
  */



/* ahmi interrupt enable mask */
#define AHMI_IT_EN                                                          ((uint32_t)0x80000000)
#define AHMI_IT_DIS                                                         ((uint32_t)0x7fffffff)

/* dram cache time over interrupt mask */
#define IT_DC_RDOVER_EN                                                 ((uint32_t)0x00000008)
#define IT_DC_RDOVER_DIS                                                ((uint32_t)0xfffffff7)

/* source buffer ending not found interrupt mask */
#define IT_SB_ENF_EN                                                        ((uint32_t)0x00000004)
#define IT_SB_ENF_DIS                                                       ((uint32_t)0xfffffffb)

/* source buffer read time over interrupt mask */
#define IT_SB_RDOVER_EN                                                 ((uint32_t)0x00000002)
#define IT_SB_RDOVER_DIS                                                ((uint32_t)0x0000000d)

/* drawing done mask */
#define IT_DRAW_DONE_EN                                                 ((uint32_t)0x00000001)
#define IT_DRAW_DONE_DIS                                                ((uint32_t)0xfffffffe)

/* core0 enable mask */
#define CORE0_EN                                                                ((uint32_t)0x00000001)
#define CORE0_DIS                                                               ((uint32_t)0xfffffffe)

/* core1 enable mask */
#define CORE1_EN                                                                ((uint32_t)0x00000002)
#define CORE1_DIS                                                               ((uint32_t)0x0000000d)

/* GPE start mask */
#define GPE_START                                                               ((uint32_t)0x00000001)
#define GPE_END                                                                 ((uint32_t)0xfffffffe)

/* Reset Dram Cache. */
#define DRAMCACHEReset_EN                                                       ((uint32_t)0x00000002)
#define DRAMCACHEReset_DIS                                                      ((uint32_t)0xfffffffd)

/**
  * @}
  */

/** @defgroup AHMI_Private_Functions
  * @{
  */
static struct {
    uint16_t width;
    uint16_t height;
    uint32_t rotation;
} _screen = {.width = 800, .height = 480};

static void LL_AHMI_ScreenInit(uint16_t width, uint16_t height)
{
    _screen.width = width;
    _screen.height = height;
}

static uint16_t LL_AHMI_GetScreenWidth(void)
{
    return _screen.width;
}

static uint16_t LL_AHMI_GetScreenHeight(void)
{
    return _screen.height;
}

static uint32_t LL_AHMI_GetRotation(void)
{
    return _screen.rotation;
}

static void LL_AHMI_SetRotation(uint32_t rotation)
{
    _screen.rotation = rotation;
}

/**
  * @brief  Initializes the LL_AHMI.
  * @param  AHMI_InitStruct: pointer to a LL_AHMI_InitTypeDef structure
  *         that contains the configuration information for the LL_AHMI.
  * @retval None
  */

void LL_AHMI_Init(LL_AHMI_InitTypeDef* AHMI_InitStruct)
{
    uint32_t tmpreg = 0;

    /* enable interrupt of ahmi */
    tmpreg = LL_AHMI->IMR;
    tmpreg |= (uint32_t)(/*AHMI_IT_EN |*/ IT_DC_RDOVER_EN | IT_SB_ENF_EN |IT_SB_RDOVER_EN | IT_DRAW_DONE_EN);
    LL_AHMI->IMR = tmpreg;

    /* set output rotation according to OUTPUT_Rotation */
    tmpreg = LL_AHMI->ORR;
    tmpreg &= LL_AHMI_OUTPUT_ROTATION_MASK;
    tmpreg |= AHMI_InitStruct->OUTPUT_Rotation;
    LL_AHMI->ORR = tmpreg;

    /* set X/Y direction start and end tile according to XDIR_StartTile,YDIR_StartTile,XDIR_EndTile,YDIR_EndTile */
    LL_AHMI->DTBR = (uint32_t)(AHMI_InitStruct->XDIR_StartTile | (AHMI_InitStruct->YDIR_StartTile << 8)
                                        | (AHMI_InitStruct->XDIR_EndTile << 16) | AHMI_InitStruct->YDIR_EndTile << 24);

    /* set maximum size of source buffer according to MAX_SB */
    LL_AHMI->MER = AHMI_InitStruct->MAX_SB;

    /* set source buffer base address according to SB_BASE */
    LL_AHMI->SBR = AHMI_InitStruct->SB_BASE;

    /* set frame buffer base address according to FB_BASE */
    LL_AHMI->FBR = AHMI_InitStruct->FB_BASE;

    /* set frame width and height according to FRAME_Width and FRAME_Hight */
    LL_AHMI->FSR = (uint32_t)(AHMI_InitStruct->FRAME_Width | (AHMI_InitStruct->FRAME_Hight << 16));

    LL_AHMI->OUTPUTFORMAT = ((DISPLAY->CR >> DISPLAY_COLOR_MODE_Pos) & 0x7);//LL_AHMI_OUTPUTFORMAT_SFBC;

    if(LL_AHMI->OUTPUTFORMAT == LL_AHMI_OUTPUTFORMAT_Y8)
    {
        LL_AHMI->YW = 0x154AA55;//R weight 0.33; G weight 0.33; B weight 0.33;
    }
    /* GPE start */
//  LL_AHMI->SR |= GPE_START;

    /* wait until drawing done */
//  while(!(LL_AHMI->STR & LL_AHMI_ST_DRAW_DONE));
}

/**
  * @brief  Fills each AHMI_InitStruct member with its default value.
  * @param  AHMI_InitStruct: pointer to a LL_AHMI_InitTypeDef structure
  *         which will be initialized.
  * @retval None
  */
void LL_AHMI_StructInit(LL_AHMI_InitTypeDef* AHMI_InitStruct)
{
  /* AHMI_InitStruct members default value */
    AHMI_InitStruct->OUTPUT_Rotation = LL_AHMI_DEGREE0;
    AHMI_InitStruct->XDIR_StartTile = 0x00;
    AHMI_InitStruct->YDIR_StartTile = 0x00;
    AHMI_InitStruct->XDIR_EndTile = (LL_AHMI_GetScreenWidth() + TILESIZE - 1) / TILESIZE - 1;
    AHMI_InitStruct->YDIR_EndTile = (LL_AHMI_GetScreenHeight() + TILESIZE - 1) / TILESIZE - 1;
    AHMI_InitStruct->MAX_SB = 0x00000400;
    AHMI_InitStruct->SB_BASE = 0;
    AHMI_InitStruct->FB_BASE = 0;
    AHMI_InitStruct->FRAME_Width = (DISPLAY->CH0_PR1 & 0xFFFF0000) >> 16;
    AHMI_InitStruct->FRAME_Hight = (DISPLAY->CH0_PR3 & 0xFFFF0000) >> 16;
}

/**
  * @brief  Enables or disables the specified LL_AHMI core.
    *   @param  COREx: core number.
    *                   This parameter can be: LL_AHMI_CORE0 or LL_AHMI_CORE1.
    * @param  NewState: new state of the core.
  *         This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void LL_AHMI_CoreCmd(uint8_t COREx, FunctionalState NewState)
{
    /* Check the parameters */
    assert_param(LL_AHMI_IS_CORE(COREx));
    assert_param(IS_FUNCTIONAL_STATE(NewState));

    if (NewState != DISABLE)
    {
        /* Enable specified core */
        if (COREx == LL_AHMI_CORE0)
        {
            LL_AHMI->SIR |= CORE0_EN;
        }
        else
        {
            LL_AHMI->SIR |= CORE1_EN;
        }
    }
    else
    {
        /* Disable specified core */
        if (COREx == LL_AHMI_CORE0)
        {
            LL_AHMI->SIR &= CORE0_DIS;
        }
        else
        {
            LL_AHMI->SIR &= CORE1_DIS;
        }
    }
}

/**
  * @brief  Reset LL_AHMI.
    * @param  NewState: new state of the GPE.
  *         This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void LL_AHMI_Reset(void)
{
    /* LL_AHMI reset */
    LL_AHMI->CT |= 0x1;
    HAL_Delay(100);
    LL_AHMI->CT &= (~0x1);
    HAL_Delay(100);
}


/**
  * @brief  Reset DramCache.
  * @param  
  * @retval None
  */
__WEAK void DramCache_Reset(void)
{
    /* DramCache reset */
    LL_AHMI->CT |= DRAMCACHEReset_EN;
    LL_AHMI->CT &= DRAMCACHEReset_DIS;
}

/**
  * @brief  Enables or disables GPE.
    * @param  NewState: new state of the GPE.
  *         This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void LL_AHMI_SetGpeCmd(FunctionalState NewState)
{
    /* Check the parameters */
    assert_param(IS_FUNCTIONAL_STATE(NewState));

    if (NewState != DISABLE)
    {
        /* GPE start */
        LL_AHMI->SR |= GPE_START;
    }
    else
    {
        /* GPE end */
        LL_AHMI->SR &= GPE_END;
    }
}

/**
    *   @brief get LL_AHMI specified status.
    *   @param AHMI_Status: specified ahmi status.
    *                This parameter can be: LL_AHMI_ST_ALTOR32_DONE,LL_AHMI_ST_DC_RDOVER,LL_AHMI_ST_SB_ENF,LL_AHMI_ST_SB_RDOVER,LL_AHMI_ST_DRAW_DONE.
    *   @retval return specified status.
    */
uint8_t LL_AHMI_GetStatus(uint32_t AHMI_Status)
{
    uint8_t bitstatus = RESET;

    /* Check the parameters */
    assert_param(LL_AHMI_IS_STATUS(AHMI_Status));

    if (LL_AHMI->STR & AHMI_Status)
    {
        bitstatus = SET;
    }
    else
    {
        bitstatus = RESET;
    }

    return bitstatus;
}

/**
  * @brief  Enables or disables the specified LL_AHMI interrupts.
  * @param  AHMI_IT: specifies the LL_AHMI interrupt sources to be enabled or disabled.
  *   This parameter can be one of the following values:
    *           @arg LL_AHMI_IT_INTERRUPT_EN interrupt enable.
    *           @arg LL_AHMI_IT_DC_RDOVER dram cache read time over interrupt.
  *     @arg LL_AHMI_IT_SB_ENF source buffer ending not found interrupt.
    *           @arg LL_AHMI_IT_SB_RDOVER source buffer read time over interrupt.
    *           @arg LL_AHMI_IT_DRAW_DONE drawing done interrupt.
  * @param  NewState: new state of the specified LL_AHMI interrupts.
  *   This parameter can be: ENABLE or DISABLE.
  * @retval None
    */
void LL_AHMI_ITConfig(uint32_t AHMI_IT, FunctionalState NewState)
{
    /* Check the parameters */
    assert_param(LL_AHMI_IS_IT(AHMI_IT));
    assert_param(IS_FUNCTIONAL_STATE(NewState));

    if (NewState != DISABLE)
    {
        /* enable the specified interrupt */
        LL_AHMI->IMR |= AHMI_IT;
    }
    else
    {
        /* disable the specified interrupt */
        LL_AHMI->IMR &= ~AHMI_IT;
    }
}

/**
  * @brief  Enables or disables LL_AHMI interrupts.
  * @param  NewState: new state of the specified LL_AHMI interrupts.
  *   This parameter can be: ENABLE or DISABLE.
  * @retval None
    */
void LL_AHMI_InterruptConfig(FunctionalState NewState)
{
    uint32_t tmpreg = 0;
    /* Check the parameters */
    assert_param(IS_FUNCTIONAL_STATE(NewState));

    if(NewState == ENABLE)
    {
        tmpreg = LL_AHMI->IMR;
//      tmpreg |= 0x80000001;
        tmpreg |= 0x00000001;
        LL_AHMI->IMR = tmpreg;
    }
    else
    {
        tmpreg = LL_AHMI->IMR;
//      tmpreg &= 0x7FFFFFFF;
//      tmpreg |= 0x00000001;
        tmpreg &= 0x00000000;
        LL_AHMI->IMR = tmpreg;
    }

    //LL_AHMI->INTERRUPT = NewState;

}

/**
    *   @brief get LL_AHMI specified interrupt status.
    *   @param AHMI_Status: specified ahmi status.
    *                This parameter can be: LL_AHMI_ST_DC_RDOVER,LL_AHMI_ST_SB_ENF,LL_AHMI_ST_SB_RDOVER,LL_AHMI_ST_DRAW_DONE.
    *   @retval return specified interrupt status.
    */
uint8_t LL_AHMI_GetITStatus(uint32_t AHMI_Status)
{
    uint8_t bitstatus = RESET;

    /* Check the parameters */
    assert_param(LL_AHMI_IS_STATUS(AHMI_Status));

    if (LL_AHMI->INTERRUPT & AHMI_Status)
    {
        bitstatus = SET;
    }
    else
    {
        bitstatus = RESET;
    }

    return bitstatus;
}

/**
    *   @brief clear LL_AHMI specified interrupt status.
    *   @param AHMI_IT: specified interrupt.
    *   @retval None.
    */
void LL_AHMI_ClearITStatus(uint32_t AHMI_IT)
{
    ITStatus bitstatus = RESET;
    /* Check the parameters */
    assert_param(LL_AHMI_IS_IT(AHMI_IT));

    LL_AHMI->INTERRUPT &= ~AHMI_IT;
}

/**
    *   @brief set output rotation.
    *   @param Rotation: output rotation.
    *                This parameter can be: LL_AHMI_DEGREE0,LL_AHMI_DEGREE90,LL_AHMI_DEGREE180,LL_AHMI_DEGREE270.
    *   @retval None.
    */
void LL_AHMI_SetRot(uint32_t Rotation)
{
    uint32_t tmpreg = 0;

    /* config output rotation register according to Rotation */
    tmpreg = LL_AHMI->ORR;
    tmpreg &= LL_AHMI_OUTPUT_ROTATION_MASK;
    tmpreg |= Rotation;
    LL_AHMI->ORR = tmpreg;
}

/**
    *   @brief wait for ahmi core draw done.
    *   @param None.
    *   @retval None.
    */
void LL_AHMI_WaitDrawDone(void)
{
    while(((LL_AHMI->STR & 0x1) == 0))
    {
        __NOP();
    }
}

/**
    *   @brief get texture draw call count of Corex.
    *   @param Corex: core number.
    *               This parameter can be: LL_AHMI_CORE0,LL_AHMI_CORE1.
    *   @retval texture draw call count of Corex.
    */
uint32_t LL_AHMI_GetCoreCallCount(uint8_t Corex)
{
    uint32_t count = 0;

    if (Corex == LL_AHMI_CORE0)
    {
        /* get texture draw call count of core0 */
        count = LL_AHMI->RCR0;
    }
    else
    {
        /* get texture draw call count of core1 */
        count = LL_AHMI->RCR1;
    }

    return count;
}

/**
    *   @brief set texture draw call count of Corex.
    *   @param Corex: core number.
    *               This parameter can be: LL_AHMI_CORE0,LL_AHMI_CORE1.
    *   @retval texture draw call count of Corex.
    */
void LL_AHMI_SetCoreCallCount(uint8_t Corex, uint32_t count)
{
    if (Corex == LL_AHMI_CORE0)
    {
        /* set texture draw call count of core0 */
        LL_AHMI->RCR0 = count;
    }
    else
    {
        /* set texture draw call count of core1 */
        LL_AHMI->RCR1 = count;
    }
}

/**
    *   @brief get core drawing information.
    *   @param Corex: core number.
    *               This parameter can be: LL_AHMI_CORE0,LL_AHMI_CORE1.
    *   @retval draw status of Corex.
    */
FlagStatus LL_AHMI_GetCoreDrawStatus(uint8_t Corex, uint32_t Information)
{
    FlagStatus bitstatus = RESET;

    if (Corex == LL_AHMI_CORE0)
    {
        if (LL_AHMI->DIR0 & Information)
        {
            bitstatus = SET;
        }
        else
        {
            bitstatus = RESET;
        }
    }
    else
    {
        if (LL_AHMI->DIR1 & Information)
        {
            bitstatus = SET;
        }
        else
        {
            bitstatus = RESET;
        }
    }

    return bitstatus;
}

/**
    *   @brief set cut window coordinate.
    *   @param x0: x0 coordinate 1.11.4.
    *          y0: y0 coordinate 1.11.4.
    *          x1: x1 coordinate 1.11.4.
    *          y1: y1 coordinate 1.11.4.
    *          x2: x2 coordinate 1.11.4.
    *          y2: y2 coordinate 1.11.4.
    *          x3: x3 coordinate 1.11.4.
    *          y3: y4 coordinate 1.11.4.
    *   @retval none.
    */
void LL_AHMI_SetWindowCoordinate(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t x3, int16_t y3)
{
    int32_t temp;

    temp = ((x0 << 16) | y0);
    LL_AHMI->WCP0 = temp;

    temp = ((x1 << 16) | y1);
    LL_AHMI->WCP1 = temp;

    temp = ((x2 << 16) | y2);
    LL_AHMI->WCP2 = temp;

    temp = ((x3 << 16) | y3);
    LL_AHMI->WCP3 = temp;

    LL_AHMI->EWC = 1;
}

/**
    *   @brief Config LL_AHMI module and start gate clock.
    *   @param
    *   @retval
    */
void LL_AHMI_Config(void)
{
    LL_AHMI_InitTypeDef AHMI_InitStruct;

    /* Reset LL_AHMI. */
    LL_AHMI_Reset();
    
    LL_AHMI_ITConfig(LL_AHMI_IT_DC_RDOVER, ENABLE);
    LL_AHMI_ITConfig(LL_AHMI_IT_SB_ENF, ENABLE);
    LL_AHMI_ITConfig(LL_AHMI_IT_SB_RDOVER, ENABLE);
    LL_AHMI_ITConfig(LL_AHMI_IT_DRAW_DONE, ENABLE);

    LL_AHMI_StructInit(&AHMI_InitStruct);
    LL_AHMI_Init(&AHMI_InitStruct);

    LL_AHMI_SetCoreCallCount(LL_AHMI_CORE0,0);
    LL_AHMI_SetCoreCallCount(LL_AHMI_CORE1,0);

    LL_AHMI_GateClockEnable();
    LL_AHMI_DisableWindowCut();
}

/**
  * @}
  */

/**
  * @}
  */

/**
  * @}
  */
#endif /* HAL_AHMI_MODULE_ENABLED */
/************************END OF FILE****/


