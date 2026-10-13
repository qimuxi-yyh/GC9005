/**
  ******************************************************************************
  * @file    gc9002_hal_display.c
  * @author  GraphichinaSX Team
  * @version V1.0.1
  * @date    2023/04/11
  * @brief   This file provides all the DISPLAY firmware functions.
  ******************************************************************************
  */
#include "gc90xx_hal.h"
#ifdef HAL_AHMI_MODULE_ENABLED

void AHMI_StructInit(AHMI_InitTypeDef *AHMI_InitStruct)
{   
    assert_param(AHMI_InitStruct != NULL);
	AHMI_InitStruct->Gate_CLK_EN             = AHMI_ENABLE;
	AHMI_InitStruct->DramCacheReset          = AHMI_DISABLE;
	AHMI_InitStruct->AHMI_CoreReset          = AHMI_DISABLE;
    AHMI_InitStruct->ROTATION                = AHMI_Rotation_0;
    AHMI_InitStruct->FilterRange             = 128;
    AHMI_InitStruct->MAX_SIZE_OF_SB_BUFFR    = 32;
	AHMI_InitStruct->FB_BASE_ADDR            = 0x30000000; //slave:0x30000000;master:0x20000100;
    AHMI_InitStruct->FRAME_HEIGHT            = 320; 
	AHMI_InitStruct->FRAME_WIDTH             = 240;
    AHMI_InitStruct->OUTPUT_COLOR_BITS       = AHMI_RGB565;
    AHMI_InitStruct->YR_W                    = 85;
    AHMI_InitStruct->YG_W                    = 85;
    AHMI_InitStruct->YB_W                    = 85;
}

void AHMI_Init(AHMI_InitTypeDef *AHMI_InitStruct)
{
    uint32_t tempreg = 0;
    ((union _AHMI_CONTROL *)&tempreg)->bit.Gate_CLK_EN = AHMI_InitStruct->Gate_CLK_EN;
    ((union _AHMI_CONTROL *)&tempreg)->bit.AHMI_CORE_RESET = AHMI_InitStruct->AHMI_CoreReset;
    ((union _AHMI_CONTROL *)&tempreg)->bit.DRAM_CACHE_RESET = AHMI_InitStruct->DramCacheReset;
    AHMI->CONTROL.reg_u32val = tempreg;

    tempreg = 0;
    ((union _AHMI_FRAM_SIZE *)&tempreg)->bit.FRAME_WIDTH = AHMI_InitStruct->FRAME_WIDTH;
    ((union _AHMI_FRAM_SIZE *)&tempreg)->bit.FRAME_HEIGHT = AHMI_InitStruct->FRAME_HEIGHT;
    AHMI->FRAM_SIZE.reg_u32val = tempreg;

    tempreg = AHMI->ORR.reg_u32val;
	(*(union _AHMI_ORR *)&tempreg).bit.ROTATION = AHMI_InitStruct->ROTATION;
    AHMI->ORR.reg_u32val = tempreg;
	
    AHMI->OUTPUT_BIT        = AHMI_InitStruct->OUTPUT_COLOR_BITS;
    AHMI->MAX_ELE_SB        = AHMI_InitStruct->MAX_SIZE_OF_SB_BUFFR;
    AHMI->FB_BASE_ADDR      = AHMI_InitStruct->FB_BASE_ADDR;
}

/**
	*	@brief Config AHMI module and start gate clock.
	*	@param 
	*	@retval 
	*/
void AHMI_Config(void)
{
	uint32_t tempreg;
	AHMI_InitTypeDef AHMI_InitStruct;
	
	/* Wait AHMI Draw Done */
	while(AHMI->SR.bit.DrawDone == 0);
	
    AHMI_Reset();
    
    AHMI_StructInit(&AHMI_InitStruct);
    
	AHMI_Init(&AHMI_InitStruct);
	
	tempreg = 0;
	((union _AHMI_START *)&tempreg)->reg_u32val = AHMI->START.reg_u32val;
	((union _AHMI_START *)&tempreg)->bit.alpha_reverse_in_byte = 0;
	AHMI->START.reg_u32val = tempreg;
	
	AHMI->CORE0_RASTER_COUNT = 0;
	AHMI->CORE1_RASTER_COUNT = 0;
	
    GPE_Cmd(DISABLE);
}
/**
	*	@brief set tile box
	*	@param XStart: X direction of start tile.
	* @param YStart: Y direction of start tile.
	*	@param X direction of end tile.
	* @param Y direction of end tile.
	*	@retval None.
	*/
void AHMI_TileBox(uint8_t XStart, uint8_t YStart, uint8_t XEnd, uint8_t YEnd)
{
    uint32_t tempreg = 0;
    ((union _AHMI_DRAW_TILE_BOX *)&tempreg)->bit.X_START_TILE = XStart;
    ((union _AHMI_DRAW_TILE_BOX *)&tempreg)->bit.Y_START_TILE = YStart;
    ((union _AHMI_DRAW_TILE_BOX *)&tempreg)->bit.X_STOP_TILE = XEnd;
    ((union _AHMI_DRAW_TILE_BOX *)&tempreg)->bit.Y_STOP_TILE = YEnd;
    AHMI->DRAW_TILE_BOX.reg_u32val	= tempreg;
}

/**
    *   @brief set frame size.
    *   @param Width: frame width.
    *   @param Height: frame height.
    *   @retval None.
    */
void AHMI_SetFrameSize(uint16_t Width, uint16_t Height)
{
    uint32_t tempreg = 0;
    ((union _AHMI_FRAM_SIZE *)&tempreg)->bit.FRAME_WIDTH = Width;
    ((union _AHMI_FRAM_SIZE *)&tempreg)->bit.FRAME_HEIGHT = Height;
    AHMI->FRAM_SIZE.reg_u32val = tempreg;
}

/**
    *   @brief set output rotation.
    *   @param Rotation: output rotation.
    *                This parameter can be: DEGREE0,DEGREE90,DEGREE180,DEGREE270.
    *   @retval None.
    */
void AHMI_SetRot(uint32_t Rotation)
{
    union _AHMI_ORR tempreg = {.reg_u32val = AHMI->ORR.reg_u32val};
	tempreg.bit.ROTATION = Rotation;
	AHMI->ORR.reg_u32val = tempreg.reg_u32val;
}

/**
    *   @brief set frame buffer base address.
    *   @param FBAdress: frame buffer base address.
    *   @retval None.
    */
void AHMI_SetFBAdress(uint32_t FBAdress)
{
	AHMI->FB_BASE_ADDR = FBAdress;
}

/**
    *   @brief set output frame format.
    *   @param format output frame format.
    *   @retval none
    */
void AHMI_SetOutputFormat(uint32_t format)
{
    AHMI->OUTPUT_BIT = format;
}

/**
  * @brief  Reset AHMI.
	* @param  NewState: new state of the GPE.
  *         This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void AHMI_Reset(void)
{
	union _AHMI_CONTROL tempreg = {.reg_u32val = AHMI->CONTROL.reg_u32val};
	/* AHMI reset */
	tempreg.bit.AHMI_CORE_RESET = 0x1;
	AHMI->CONTROL.reg_u32val = tempreg.reg_u32val;
    HAL_Delay(100);
	tempreg.bit.AHMI_CORE_RESET = 0x0;
	AHMI->CONTROL.reg_u32val = tempreg.reg_u32val;
    HAL_Delay(100);
}

/**
  * @brief  Enables or disables GPE.
	* @param  NewState: new state of the GPE.
  *         This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void GPE_Cmd(FunctionalState NewState)
{
    union _AHMI_START tempreg = {.reg_u32val = AHMI->START.reg_u32val};
    tempreg.reg_u32val = AHMI->START.reg_u32val;
    tempreg.bit.GPE_Start = NewState;
    AHMI->START.reg_u32val = tempreg.reg_u32val;
}

void AHMI_SetTimeout(uint32_t width, uint32_t height)
{
	AHMI->MAX_DRAW_CALL_CYCLE = (width*height*5*4);
}

#endif /* HAL_AHMI_MODULE_ENABLED */
