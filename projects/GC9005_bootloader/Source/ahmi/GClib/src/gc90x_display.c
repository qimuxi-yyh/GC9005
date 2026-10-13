
/* Includes ------------------------------------------------------------------*/
#include <gc90xx_hal.h>
#include "gc90x_display.h"
#include "inno_dphy/inno_dphy.h"
#include "cfg_c1.h"
#include "mipi_chip_driver.h"


static DISPLAY_HandleTypeDef hdisp = {.Instance = DISPLAY};

/**
  * @brief  Deinitializes the DISPLAY registers to their default reset values.
  * @param
  * @retval None
  */
void DISPLAY_DeInit(void)
{
    DISPLAY->CR &= ~(DISPLAY_ENABLE);
}

/**
  * @brief  Initializes the DISPLAY.
  * @param  DISPLAY_InitStruct: pointer to a DISPLAY_InitTypeDef structure
  *         that contains the configuration information for the DISPLAY.
  * @retval None
  */

void DISPLAY_Init(DISPLAY_InitTypeDef* DISPLAY_InitStruct)
{
    uint32_t tmpreg = 0;
//
//    /*---------------------- display CR configuration ----------------------*/
//    tmpreg |= (uint32_t)DISPLAY_InitStruct->DISPLAY_OUTPUT_Mode | DISPLAY_InitStruct->DISPLAY_COLOR_Mode |
//                                DISPLAY_InitStruct->DISPLAY_CHANNEL0_Status | DISPLAY_InitStruct->DISPLAY_CHANNEL1_Status |
//                                DISPLAY_InitStruct->DISPLAY_ENLARGE_Status | DISPLAY_InitStruct->DISPLAY_UPDATERAM_Status |
//                                DISPLAY_InitStruct->DISPLAY_VS_Invert | DISPLAY_InitStruct->DISPLAY_HS_Invert |
//                                DISPLAY_InitStruct->DISPLAY_CLK_Invert;
//    DISPLAY->CR = tmpreg;
}

/**
  * @brief  Fills each DISPLAY_InitStruct member with its default value.
  * @param  DISPLAY_InitStruct: pointer to a DISPLAY_InitTypeDef structure
  *         which will be initialized.
  * @retval None
  */
//void DISPLAY_StructInit(DISPLAY_InitTypeDef* DISPLAY_InitStruct)
//{
//  /* DISPLAY_InitStruct members default value */
//    DISPLAY_InitStruct->DISPLAY_OUTPUT_Mode = DISPLAY_MODE_RGB;
//    DISPLAY_InitStruct->DISPLAY_COLOR_Mode = DISPLAY_COLOR_SFBC;
//    DISPLAY_InitStruct->DISPLAY_CHANNEL0_Status = DISPLAY_CHANNEL0_ENABLE;
//    DISPLAY_InitStruct->DISPLAY_CHANNEL1_Status = DISPLAY_CHANNEL1_DISABLE;
//    DISPLAY_InitStruct->DISPLAY_ENLARGE_Status = DISPLAY_ENLARGE_DISABLE;
//    DISPLAY_InitStruct->DISPLAY_UPDATERAM_Status = DISPLAY_UPDATERAM_ENABLE;
//    DISPLAY_InitStruct->DISPLAY_VS_Invert = DISPLAY_VS_INVERT_DISABLE;
//    DISPLAY_InitStruct->DISPLAY_HS_Invert = DISPLAY_HS_INVERT_DISABLE;
//    DISPLAY_InitStruct->DISPLAY_CLK_Invert = DISPLAY_CLK_INVERT_DISABLE;
//}

/**
  * @brief  Enables or disables the DISPLAY.
  * @param  NewState: new state of the DISPLAY.
  *         This parameter can be: ENABLE or DISABLE.
  * @retval None
  */
void DISPLAY_Cmd(FunctionalState NewState)
{
    /* Check the parameters */
    assert_param(IS_FUNCTIONAL_STATE(NewState));

    if (NewState != DISABLE)
    {
        /* Enable DISPLAY */
        //DISPLAY->CR |= DISPLAY_ENABLE;
        __HAL_DISPLAY_ENABLE(&hdisp);
    }
    else
    {
        /* Disable DISPLAY */
        //DISPLAY->CR &= ~(DISPLAY_ENABLE);
        __HAL_DISPLAY_DISABLE(&hdisp);
    }
}
//
//
///**
//  * @brief  Enable or disable the specified display interrupts.
//  * @param  DISPLAY_IT: specifies the DISPLAY interrupt sources to be enabled or disabled.
//  *   This parameter can be one of the following values:
//  *     @arg DISPLAY_INT_DRAWDONE:  display frame drawing done interrupt.
//  *     @arg DISPLAY_INT_FIFOERROR: display fifo error interrupt.
//  * @param  NewState: new state of the specified DISPLAY interrupts.
//  *   This parameter can be: ENABLE or DISABLE.
//  * @retval None
//    */
//void DISPLAY_ITConfig(uint32_t DISPLAY_IT, FunctionalState NewState)
//{
//    if (NewState != DISABLE)
//    {
//        /* enable the specified interrupt */
//        DISPLAY->IER |= DISPLAY_IT;
//    }
//    else
//    {
//        /* disable the specified interrupt */
//        DISPLAY->IER &= ~(DISPLAY_IT);
//    }
//}
//
/**
    *   @brief get display specified interrupt status.
    *   @param DISPLAY_IT: specified interrupt.
    *                This parameter can be: DISPLAY_INT_DRAWDONE, DISPLAY_INT_FIFOERROR.
    *   @retval return specified interrupt status.
    */
ITStatus DISPLAY_GetITStatus(uint32_t DISPLAY_IT)
{
//    ITStatus bitstatus = RESET;
//
//    if ((DISPLAY->ISR & DISPLAY_IT) == 0)
//    {
//        bitstatus = RESET;
//    }
//    else
//    {
//        bitstatus = SET;
//    }
//
//    return bitstatus;
    return __HAL_DISPLAY_GET_FLAG(&hdisp, DISPLAY_IT);
}

/**
    *   @brief get display specified interrupt status.
    *   @param DISPLAY_IT: specified interrupt.
    *                This parameter can be: DISPLAY_INT_DRAWDONE, DISPLAY_INT_FIFOERROR.
    *   @retval return specified interrupt status.
    */
void DISPLAY_ClearITStatus(uint32_t DISPLAY_IT)
{
//    DISPLAY->ISR &= ~DISPLAY_IT;
    __HAL_DISPLAY_CLEAR_FLAG(&hdisp, DISPLAY_IT);
}

/**
    *   @brief set channel0 frame base address
    *   @param FrameBaseAddress: primary frame base address to set
    *   @retval none
    */
void DISPLAY_SetChannel0Address(uint32_t FrameBaseAddress)
{
    hdisp.Init.Par.BaseAddr0 = FrameBaseAddress;
    __HAL_DISPLAY_SET_CHANNEL0_ADDRESS(&hdisp, FrameBaseAddress);
}

/**
    *   @brief set channel1 frame base address
    *   @param FrameBaseAddress: primary frame base address to set
    *   @retval none
    */
void DISPLAY_SetChannel1Address(uint32_t FrameBaseAddress)
{
    hdisp.Init.Par.BaseAddr1 = FrameBaseAddress;
    __HAL_DISPLAY_SET_CHANNEL1_ADDRESS(&hdisp, FrameBaseAddress);
}

///**
//    *   @brief get channel0 frame base address
//    *   @param none
//    *   @retval channel0 frame base address
//    */
//uint32_t DISPLAY_GetChannel0Address(void)
//{
//    return DISPLAY->PAR0;
//}
//
///**
//    *   @brief get channel1 frame base address
//    *   @param none
//    *   @retval channel0 frame base address
//    */
//uint32_t DISPLAY_GetChannel1Address(void)
//{
//    return DISPLAY->PAR1;
//}
//
///**
//    *   @brief set display parameter
//    *   @param Hpixels: horizental pixels.
//    *   @param HSyncPW: horizental sync pulse width.
//    *   @param HFnPrch: horizental front porch.
//    *   @param HBkPrch: horizental back porch.
//    *   @param VLines: vertical pixels.
//    *   @param VSyncPW: vertical sync pulse width.
//    *   @param VFnPrch: vertical front porch.
//    *   @param VBkPrch: vertical front porch.
//    *   @retval none
//    */
//void DISPLAY_SetParam(uint16_t Hpixels, uint16_t HSyncPW, uint16_t HFnPrch, uint16_t HBkPrch,
//                                                 uint16_t VLines, uint16_t VSyncPW, uint16_t VFnPrch, uint16_t VBkPrch)
//{
//    DISPLAY->PR1 = (uint32_t)(Hpixels << 16 | HSyncPW);
//    DISPLAY->PR2 = (uint32_t)((HFnPrch - 1) << 16 | (HBkPrch + 1));
//    DISPLAY->PR3 = (uint32_t)(VLines  << 16 | VSyncPW);
//    DISPLAY->PR4 = (uint32_t)((VFnPrch - 1) << 16 | (VBkPrch + 1));
//
//    DISPLAY->FTB = (uint32_t)(Hpixels * VLines);
//}
void DISPLAY_SetPriParamForRotate(void)
{
    __HAL_DISPLAY_GET_CHANNEL0_ADDRESS(&hdisp);
}
///**
//    *   @brief adjust RGB parameter.
//    *   @param Contrast: contrast to adjust.
//    */
//void DISPLAY_SetContrast(uint32_t contrast)
//{
//    uint32_t temp = 0;
//
//    temp = DISPLAY->CAF1;
//    temp &= 0x0000FFFF;
//    temp |= (contrast << 16);
//
//    DISPLAY->CAF1 = temp;
//}
//
///**
//    *   @brief adjust RGB parameter.
//    *   @param Contrast: contrast to adjust.
//    */
//void DISPLAY_SetBright(uint32_t bright)
//{
//    uint32_t temp = 0;
//
//    temp = DISPLAY->CAF1;
//    temp &= 0xFFFF0000;
//    temp |= bright;
//
//    DISPLAY->CAF1 = (uint32_t)temp;
//}
//
///**
//    *   @brief adjust RGB parameter.
//    *   @param Contrast: contrast to adjust.
//    */
//void DISPLAY_SetSaturability(uint32_t saturability)
//{
//    DISPLAY->CAF2 = (uint32_t)saturability;
//}

/**
    *   @brief get channel1 frame base address
    *   @param none
    *   @retval channel0 frame base address
    */
uint32_t DISPLAY_GetChannel1Address(void)
{
    return __HAL_DISPLAY_GET_CHANNEL1_ADDRESS(&hdisp);
}

/**
    *   @brief set display parameter
    *   @param Hpixels: horizental pixels.
    *   @param HSyncPW: horizental sync pulse width.
    *   @param HFnPrch: horizental front porch.
    *   @param HBkPrch: horizental back porch.
    *   @param VLines: vertical pixels.
    *   @param VSyncPW: vertical sync pulse width.
    *   @param VFnPrch: vertical front porch.
    *   @param VBkPrch: vertical front porch.
    *   @retval none
    */
void DISPLAY_SetParam(uint16_t Hpixels, uint16_t HSyncPW, uint16_t HFnPrch, uint16_t HBkPrch,
                                                 uint16_t VLines, uint16_t VSyncPW, uint16_t VFnPrch, uint16_t VBkPrch)
{
    DISPLAY->CH0_PR1 = (uint32_t)(Hpixels << 16 | HSyncPW);
    DISPLAY->CH0_PR2 = (uint32_t)((HFnPrch - 1) << 16 | (HBkPrch + 1));
    DISPLAY->CH0_PR3 = (uint32_t)(VLines  << 16 | VSyncPW);
    DISPLAY->CH0_PR4 = (uint32_t)((VFnPrch - 1) << 16 | (VBkPrch + 1));

    DISPLAY->CH0_FTB = (uint32_t)(Hpixels * VLines);
}
void DISPLAY_SetParamForRotate(void)
{
    uint32_t temp = 0;

    temp = DISPLAY->CH0_PR1 & 0xFFFF0000;
    DISPLAY->CH0_PR1 &= 0x0000FFFF;
    DISPLAY->CH0_PR1 |= (DISPLAY->CH0_PR1 & 0xFFFF0000);
    DISPLAY->CH0_PR3 &= 0x0000FFFF;
    DISPLAY->CH0_PR3 |= temp;
}
/**
    *   @brief adjust RGB parameter.
    *   @param Contrast: contrast to adjust.
    */
//void DISPLAY_SetContrast(uint32_t contrast)
//{
//    uint32_t temp = 0;
//
////    temp = DISPLAY->CAF1;
////    temp &= 0x0000FFFF;
////    temp |= (contrast << 16);
////
////    DISPLAY->CAF1 = temp;
//}

/**
    *   @brief adjust RGB parameter.
    *   @param Contrast: contrast to adjust.
    */
//void DISPLAY_SetBright(uint32_t bright)
//{
//    uint32_t temp = 0;
//
//    temp = DISPLAY->CAF1;
//    temp &= 0xFFFF0000;
//    temp |= bright;
//
//    DISPLAY->CAF1 = (uint32_t)temp;
//}

/**
    *   @brief adjust RGB parameter.
    *   @param Contrast: contrast to adjust.
    */
void DISPLAY_SetSaturability(uint32_t saturability)
{
//    DISPLAY->CAF2 = (uint32_t)saturability;
}

uint32_t SetChxDisplayContrast(uint32_t channel, uint32_t contrast)
{
//    uint32_t tempContrast = 0;
    uint32_t ret = 1;
    
//    if(contrast > 200)
//    {
//        tempContrast = 0;
//        ret = 0;
//    }
//    else if((contrast >= 100) && (contrast <= 200))
//    {
//        tempContrast = (contrast - 100) * 255 / 100;
//    }
//    else
//    {
//        tempContrast = 0x100 + contrast * 255 / 100;
//    }

    HAL_SetDisplayContrast(&hdisp, channel, contrast);

    return ret;
}

uint32_t SetDisplayContrast(uint32_t contrast)
{
    return SetChxDisplayContrast(DISPLAY_CHANNEL0, contrast);
}

uint32_t SetCh1DisplayContrast(uint32_t contrast)
{
    return SetChxDisplayContrast(DISPLAY_CHANNEL1, contrast);
}

uint32_t SetChxDisplayBrightness(uint32_t channel, uint32_t bright)
{
//    uint32_t tempBright = 0;
    uint32_t ret = 1;

//    if(bright > 200)
//    {
//        tempBright = 0;
//        ret = 0;
//    }
//    else if((bright >= 100) && (bright <= 200))
//    {
//        tempBright = (bright - 100) * 255 / 100;
//    }
//    else
//    {
//        tempBright = 0x100 + bright * 255 / 100;
//    }

    HAL_SetDisplayBrightness(&hdisp, channel, bright);

    return ret;
}

uint32_t SetDisplayBrightness(uint32_t bright)
{
    return SetChxDisplayBrightness(DISPLAY_CHANNEL0, bright);
}

uint32_t SetCh1DisplayBrightness(uint32_t bright)
{
    return SetChxDisplayBrightness(DISPLAY_CHANNEL1, bright);
}

uint32_t SetChxDisplaySaturation(uint32_t channel, uint32_t saturation)
{
    uint32_t ret = 1;
//    uint32_t tempSaturation = 0;
//
//    if(saturation > 200)
//    {
//        tempSaturation = 0;
//        ret = 0;
//    }
//    else if((saturation >= 100) && (saturation <= 200))
//    {
//        tempSaturation = (saturation - 100) * 255 / 100;
//    }
//    else
//    {
//        tempSaturation = 0x100 + saturation * 255 / 100;
//    }

    HAL_SetDisplaySaturation(&hdisp, channel, saturation, 0);
    return ret;
}

uint32_t SetDisplaySaturation(uint32_t saturation)
{
    return 1;//hardware bug, no used !!!
    //return SetChxDisplaySaturation(DISPLAY_CHANNEL0, saturation);
}

uint32_t SetCh1DisplaySaturation(uint32_t saturation)
{
    return SetChxDisplaySaturation(DISPLAY_CHANNEL1, saturation);
}

enum DISPLAY_OUTMODE GetDisplayOutputMode(void)
{
    return hdisp.Init.OutputModeConfig;
}

void TEST_DPHY_MspInit(INNO_DPHY_InitTypedef* config)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    DISPLAY_CfgInfo* pCfgInfo;
    
    pCfgInfo = &config->hdisplay->CfgInfo;
    if(pCfgInfo->if_lvds_need_reset)
    {
        HAL_GPIO_StructInit(&GPIO_InitStruct);
        
        //reset signal
        GPIO_InitStruct.Pin = pCfgInfo->lvds_reset_pin;
        HAL_GPIO_Init(pCfgInfo->lvds_reset_port, &GPIO_InitStruct);
        // The screen needs to reset
        HAL_GPIO_WritePin(pCfgInfo->lvds_reset_port, GPIO_InitStruct.Pin, GPIO_PIN_RESET);
        for (int var = 0; var < 10000; ++var) {
            __NOP();
        }
        HAL_GPIO_WritePin(pCfgInfo->lvds_reset_port, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    }
}


extern u16 gDisplayWidth;
extern u16 gDisplayHeight;
//void InitDisplayByBin(  uint32_t PolarityPara,
//                        uint16_t Hpixels,
//                        uint16_t VLines,
//                        uint16_t HSyncPW,
//                        uint16_t VSyncPW,
//                        uint16_t HFnPrch,
//                        uint16_t VFnPrch,
//                        uint16_t HBkPrch,
//                        uint16_t VBkPrch,
//                        uint32_t VCOMutiply,
//                        uint32_t CLKINDevide,
//                        uint32_t PLLOutputDivide,
//                        uint32_t BaseAddr
//                    )
//{
//    hdisp.Init.Par.PolarityPara = PolarityPara;
//
//    hdisp.Init.Par.Cfg.Hpixels = Hpixels;
//    hdisp.Init.Par.Cfg.VLines = VLines;
//    hdisp.Init.Par.Cfg.HSyncPW = HSyncPW;
//    hdisp.Init.Par.Cfg.VSyncPW = VSyncPW;
//    hdisp.Init.Par.Cfg.HFnPrch = HFnPrch;
//    hdisp.Init.Par.Cfg.VFnPrch = VFnPrch;
//    hdisp.Init.Par.Cfg.HBkPrch = HBkPrch;
//    hdisp.Init.Par.Cfg.VBkPrch = VBkPrch;
//
//    hdisp.Init.Par.VCOMutiply = VCOMutiply;
//    hdisp.Init.Par.CLKINDevide = CLKINDevide;
//    hdisp.Init.Par.PLLOutputDivide = PLLOutputDivide;
//    hdisp.Init.Par.BaseAddr0 = BaseAddr;
//    hdisp.Init.Par.BaseAddr1 = 0;
//
//    HAL_Display_Init(&hdisp);//PLL?
//}

void DISPLAY_ParseCfg(DISPLAY_HandleTypeDef *hdisplay)
{
    hdisplay->CfgInfo.if_backlight_has_en = CFG_Get_display_if_backlight_has_en();
    hdisplay->CfgInfo.if_rgb2lvds_adapt = CFG_Get_display_if_rgb2lvds_adapt();
    hdisplay->CfgInfo.if_lvds_need_reset = CFG_Get_display_if_lvds_need_reset();
    hdisplay->CfgInfo.if_polarity_invert = CFG_Get_display_if_polarity_invert();
    hdisplay->CfgInfo.backlight_en_port = CFG_pCfg2Port(CFG_Get_display_backlight_en_port());
    hdisplay->CfgInfo.backlight_en_pin = CFG_u32Cfg2Pin(CFG_Get_display_backlight_en_pin());
    hdisplay->CfgInfo.lvds_reset_port = CFG_pCfg2Port(CFG_Get_display_lvds_reset_port());
    hdisplay->CfgInfo.lvds_reset_pin = CFG_u32Cfg2Pin(CFG_Get_display_lvds_reset_pin());

    hdisplay->CfgInfo.if_mipi_need_reset = CFG_Get_mipi_screen_if_need_reset();
    hdisplay->CfgInfo.mipi_rst_en_port = CFG_pCfg2Port(CFG_Get_mipi_screen_reset_port());
    hdisplay->CfgInfo.mipi_rst_en_pin = CFG_u32Cfg2Pin(CFG_Get_mipi_screen_reset_pin());
    hdisplay->CfgInfo.if_mipi_need_cmd_cfg = CFG_Get_mipi_screen_if_need_conf();
    hdisplay->CfgInfo.delay_after_screen_rst = CFG_Get_mipi_screen_reset_delay();
    hdisplay->CfgInfo.delay_after_sleep_out = CFG_Get_mipi_screen_sleep_out_delay();
}

void HAL_DISPLAY_MspInit(DISPLAY_HandleTypeDef *hdisplay)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  if(hdisplay->Instance==DISPLAY)
  {
    HAL_GPIO_StructInit(&GPIO_InitStruct);

    if(hdisplay->Init.OutputModeConfig == DISPALY_OUTMODE_RGB888)
    {
        GPIO_InitStruct.Alternate = GPIO_AF1;
        GPIO_InitStruct.Pin = 0xFFFFFFF;  //PD0-PD27
        HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

        HAL_RCC_SetDISPCLK(hdisplay->Init.Par.dispPrescaler, 0);
        HAL_RCC_DISPCLKConfigEx(hdisplay->Init.Par.VCOMutiply, hdisplay->Init.Par.CLKINDevide, hdisplay->Init.Par.PLLOutputDivide, 0);
        HAL_RCC_ResetDISP();
    }
    else if((hdisplay->Init.OutputModeConfig >= DISPALY_OUTMODE_LVDS_SINGLE_SCREEN_SINGLE_CHANNEL) && (hdisplay->Init.OutputModeConfig <= DISPALY_OUTMODE_LVDS_SINGLE_SCREEN_DOUBLE_CHANNEL))
    {
        HAL_RCC_DispConfig(hdisplay->Init.Par.VCOMutiply, hdisplay->Init.Par.CLKINDevide,
                           hdisplay->Init.Par.PLLOutputDivide, hdisplay->Init.Par.dispPrescaler, 1);
    }
    else if(hdisplay->Init.OutputModeConfig == DISPALY_OUTMODE_MIPI)
    {
        HAL_RCC_SetDISPCLK(hdisplay->Init.Par.dispPrescaler, 1);
        HAL_RCC_DISPCLKConfigEx(hdisplay->Init.Par.VCOMutiply, hdisplay->Init.Par.CLKINDevide, hdisplay->Init.Par.PLLOutputDivide, 1);
        HAL_RCC_ResetDISP();
    }
    else
    {

    }

    /* Judge if has Backlight enable PIN, note: only some big resolution Display has backlight enable PIN */
    if(hdisplay->CfgInfo.if_backlight_has_en)
    {
        GPIO_InitStruct.Alternate = GPIO_AF0;
        GPIO_InitStruct.Pin = hdisplay->CfgInfo.backlight_en_pin;
        HAL_GPIO_Init(hdisplay->CfgInfo.backlight_en_port, &GPIO_InitStruct);

        HAL_GPIO_WritePin(hdisplay->CfgInfo.backlight_en_port, GPIO_InitStruct.Pin, GPIO_PIN_SET);
    }
  }
}
void InitDisplayByBin(  uint32_t PolarityPara,
                        DISPLAY_BinConfPar* cfg,
                        uint32_t outputMode,
//                        uint32_t ch1Enable,
                        uint32_t ch1PolarityPara,
                        DISPLAY_BinConfPar* ch1cfg,
                        uint32_t VCOMutiply,
                        uint32_t CLKINDevide,
                        uint32_t PLLOutputDivide,
                        uint32_t dispPrescaler,
                        uint32_t BaseAddr0,
                        uint32_t BaseAddr1
                    )
{
    HAL_Display_StructInit(&hdisp.Init);
    //hdisp.Init.ColorMode = DISPLAY_COLOR_MODE_RGB565;  //can't use 565, because display content will have ripple

    if(outputMode == DISPALY_OUTMODE_RGB888)
    {
        // one RGB888 for one screen
        hdisp.Init.OutputMode = DISPLAY_OUTPUT_MODE_RGB;
    }
    else if(outputMode == DISPALY_OUTMODE_LVDS_SINGLE_SCREEN_SINGLE_CHANNEL)
    {
        // one lvds channel for one screen
        hdisp.Init.OutputMode = DISPLAY_OUTPUT_MODE_LVDS;
        hdisp.Init.Channel0Status = DISPLAY_CHANNEL0_ENABLE;
        hdisp.Init.Channel1Status = DISPLAY_CHANNEL1_DISABLE;
    }
    else if(outputMode == DISPALY_OUTMODE_LVDS_DOUBLE_SCREEN_SINGLE_CHANNEL)
    {
        // two lvds channel for two screen
        hdisp.Init.OutputMode = DISPLAY_OUTPUT_MODE_LVDS;
        hdisp.Init.Channel0Status = DISPLAY_CHANNEL0_ENABLE;
        hdisp.Init.Channel1Status = DISPLAY_CHANNEL1_ENABLE;
    }
    else if(outputMode == DISPALY_OUTMODE_LVDS_SINGLE_SCREEN_DOUBLE_CHANNEL)
    {
        // two lvds channel for one screen
        hdisp.Init.OutputMode = DISPLAY_OUTPUT_MODE_LVDS;
        hdisp.Init.Channel0Status = DISPLAY_CHANNEL0_ENABLE;
        //hdisp.Init.Channel1Status = DISPLAY_CHANNEL1_ENABLE;
    }
    else if(outputMode == DISPALY_OUTMODE_MIPI)
    {
        hdisp.Init.isMipiMode = 1;
        hdisp.Init.OutputMode = DISPLAY_OUTPUT_MODE_RGB;
        hdisp.Init.Channel0Status = DISPLAY_CHANNEL0_ENABLE;
        hdisp.Init.Channel1Status = DISPLAY_CHANNEL1_DISABLE;

//        assert_param(dispPrescaler < 8);
//        assert_param(PLLOutputDivide < 4);
        if((dispPrescaler > 7) || (PLLOutputDivide > 3))
        {
            return ;
        }

//        assert_param(((dispClk % 3) == 0) && (dispClk <= 198));
//        assert_param((cfg->Hpixels % 2) == 0);
//        assert_param((cfg->HBkPrch % 2) == 0);
//        assert_param((cfg->HSyncPW % 2) == 0);

        //建议设置 Hpixels HBkPrch 和 HSyncPW 都不小于10
        cfg->Hpixels += (cfg->Hpixels % 2) ? 1 : 0;
        cfg->HBkPrch += (cfg->HBkPrch % 2) ? 1 : 0;
        cfg->HSyncPW += (cfg->HSyncPW % 2) ? 1 : 0;
    }
    else
    {
        // default
        hdisp.Init.OutputMode = DISPLAY_OUTPUT_MODE_RGB;
        outputMode = 0;
    }

    hdisp.Init.OutputModeConfig = outputMode;

    hdisp.Init.Par.PolarityPara = PolarityPara;

    hdisp.Init.Par.Cfg.Hpixels = cfg->Hpixels;
    hdisp.Init.Par.Cfg.VLines  = cfg->VLines;
    hdisp.Init.Par.Cfg.HSyncPW = cfg->HSyncPW;
    hdisp.Init.Par.Cfg.VSyncPW = cfg->VSyncPW;
    hdisp.Init.Par.Cfg.HFnPrch = cfg->HFnPrch;
    hdisp.Init.Par.Cfg.VFnPrch = cfg->VFnPrch;
    hdisp.Init.Par.Cfg.HBkPrch = cfg->HBkPrch;
    hdisp.Init.Par.Cfg.VBkPrch = cfg->VBkPrch;

    if(outputMode == DISPALY_OUTMODE_MIPI)
    {
        hdisp.Init.Par.Cfg.HSyncPW = DISP_MIPI_RATE * cfg->HSyncPW;
        hdisp.Init.Par.Cfg.HBkPrch = DISP_MIPI_RATE * cfg->HBkPrch;
        hdisp.Init.Par.Cfg.HFnPrch = DISP_MIPI_RATE*(cfg->HFnPrch + cfg->Hpixels) - cfg->Hpixels;
    }

    hdisp.Init.Par.VCOMutiply = VCOMutiply;
    hdisp.Init.Par.CLKINDevide = CLKINDevide;
    hdisp.Init.Par.PLLOutputDivide = PLLOutputDivide;
    hdisp.Init.Par.dispPrescaler = dispPrescaler;
    hdisp.Init.Par.BaseAddr0 = BaseAddr0;
    hdisp.Init.Par.BaseAddr1 = 0;

    hdisp.Init.Channel1Status = DISPLAY_CHANNEL1_DISABLE;

    if(outputMode == DISPALY_OUTMODE_LVDS_DOUBLE_SCREEN_SINGLE_CHANNEL)
    {
        hdisp.Init.Channel1Status = DISPLAY_CHANNEL1_ENABLE;
        hdisp.Init.Par.Ch1PolarityPara = ch1PolarityPara;
        hdisp.Init.Par.Ch1Cfg.Hpixels = ch1cfg->Hpixels;
        hdisp.Init.Par.Ch1Cfg.VLines = ch1cfg->VLines;
        hdisp.Init.Par.Ch1Cfg.HSyncPW = ch1cfg->HSyncPW;
        hdisp.Init.Par.Ch1Cfg.VSyncPW = ch1cfg->VSyncPW;
        hdisp.Init.Par.Ch1Cfg.HFnPrch = ch1cfg->HFnPrch;
        hdisp.Init.Par.Ch1Cfg.VFnPrch = ch1cfg->VFnPrch;
        hdisp.Init.Par.Ch1Cfg.HBkPrch = ch1cfg->HBkPrch;
        hdisp.Init.Par.Ch1Cfg.VBkPrch = ch1cfg->VBkPrch;
        hdisp.Init.Par.BaseAddr1 = BaseAddr1;
    }

    /* Parse CFG parameter */
    DISPLAY_ParseCfg(&hdisp);
        
    //if you want play video by h264, please exchange r channel and b channel
    //*((volatile uint32_t *)0x50006024) = 0x800000;  //ccm_matrix_r
    //*((volatile uint32_t *)0x50006030) = 0x80;      //ccm_matrix_b

    __HAL_DISPLAY_ENABLE_IT(&hdisp, DISPLAY_DRAW_DONE_INT_ENABLE | DISPLAY_FIFO_ERROR_INT_ENABLE);
    HAL_Display_Init(&hdisp);

    uint32_t dispClk = RCC_HSE_FrequencyMHZ * VCOMutiply / CLKINDevide / pow(2, PLLOutputDivide) / pow(2, dispPrescaler);

    if(outputMode == DISPALY_OUTMODE_MIPI)
    {
        if(((dispClk % 3) != 0) || (dispClk > 198))
        {
            return ;
        }

        MIPI_InitStruct mipiInitInstance;
        mipiInitInstance.displayWidth = cfg->Hpixels; // unit: pixel
        mipiInitInstance.displayHeight = cfg->VLines; // unit: pixel
        mipiInitInstance.numLinesHBP = cfg->HBkPrch;  // unit: hline
        mipiInitInstance.numLinesHFP = cfg->HFnPrch;  // unit: hline
        mipiInitInstance.numLinesHSA = cfg->HSyncPW;  // unit: hline
        mipiInitInstance.numLinesVBP = cfg->VBkPrch;  // unit: hline
        mipiInitInstance.numLinesVFP = cfg->VFnPrch;  // unit: hline
        mipiInitInstance.numLinesVSA = cfg->VSyncPW;  // unit: hline
        mipiInitInstance.f_pixelclk = (uint32_t)(dispClk / DISP_MIPI_RATE);
        mipiInitInstance.num_lanes = CFG_Get_mipi_lane_num();
        MIPI_StructInit(&mipiInitInstance);

        //MIPIDataConvert mode: rgb
        GC_MIPIDataConvert->Reg0 = 0x9;

        if(CFG_Get_mipi_screen_if_need_reset())
        {
            MIPIChip_DriverICReset();
        }

        //mipi phy init must be front of mipi host control
        MIPIPHY_InitConfig(&mipiInitInstance);
        MIPIHostCtrl_InitConfig(&mipiInitInstance);

        if(CFG_Get_mipi_screen_if_need_conf())
        {
            MIPIChip_DriverICInit();
        }

        __HAL_DISPLAY_ENABLE(&hdisp);
    }

    if((outputMode >= DISPALY_OUTMODE_LVDS_SINGLE_SCREEN_SINGLE_CHANNEL) && (outputMode <= DISPALY_OUTMODE_LVDS_SINGLE_SCREEN_DOUBLE_CHANNEL))
    {
        INNO_DPHY_InitTypedef config;
        inno_dphy_struct_init(&config, DPHY_PLL_LVDS);
        config.hdisplay = &hdisp;
        if((dispClk >= 23) && (dispClk <= 44))  //ensure the lvds vco within 1.25GHZ~2.5GHZ
        {
            config.fbdiv = 56;
            config.postdiv = 4;
        }
        else if((dispClk >= 45) && (dispClk <= 89))  //ensure the lvds vco within 1.25GHZ~2.5GHZ
        {
            //keep fbdiv 28 postdiv 2
        }
        else if((dispClk >= 90) || (dispClk <= 178))  //ensure the lvds vco within 1.25GHZ~2.5GHZ
        {
            config.fbdiv = 14;
            config.postdiv = 1;
        }
        else
        {
            if((config.fbdiv * dispClk > LVDS_MIPI_MAX_Freq) || (config.fbdiv * dispClk < LVDS_MIPI_MIN_Freq))
            {
                UPG_LOG("lvds vco clock is not within [LVDS_MIPI_MIN_Freq, LVDS_MIPI_MAX_Freq]\r\n");
            }
            return ;
        }

        if(outputMode == 1)
        {
            //单屏-单通道LVDS
            config.dual_lvds = 0;
            config.ch0.dphy_func_mode_sel = DPHY_WORK_LVDS;
            config.ch1.dphy_func_mode_sel = DPHY_WORK_TTL;
        }
        else if(outputMode == 2)
        {
            //双屏-单通道LVDS
            config.dual_lvds = 0;
            config.ch0.dphy_func_mode_sel = DPHY_WORK_LVDS;
            config.ch1.dphy_func_mode_sel = DPHY_WORK_LVDS;
        }
        else
        {
            //单屏-双通道LVDS
            config.dual_lvds = 1;
            config.ch0.dphy_func_mode_sel = DPHY_WORK_LVDS;
            config.ch1.dphy_func_mode_sel = DPHY_WORK_LVDS;
        }

        //如果硬件反向，需要配置反向，并选择DPHY_CLK_FORMAT1
        if(hdisp.CfgInfo.if_polarity_invert)
        {
            config.ch0.data_polarity_invert = 1;
            config.ch1.data_polarity_invert = 1;
            config.ch0.output_clock = DPHY_CLK_FORMAT1;
            config.ch1.output_clock = DPHY_CLK_FORMAT1;
        }

        config.msp_init_callback = TEST_DPHY_MspInit;
        inno_dphy_init(&config);
    }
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

