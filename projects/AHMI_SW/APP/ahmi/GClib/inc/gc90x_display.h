
#ifndef __GC90x_DISPLAY_H
#define __GC90x_DISPLAY_H

#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include "gc90xx_hal_def.h"

 extern char __gcheap_start[];
/* define frame base address */
#define FRAME_BASE_ADDR                                 ((uint32_t)__gcheap_start)
#define FRAME_BASE_ADDR1                                ((uint32_t)__gcheap_start)

#define RGB888_SCREEN
//#define LVDS_SINGLE_SCREEN_SINGLE_CHANNEL
//#define LVDS_DOUBLE_SCREEN_SINGLE_CHANNEL
//#define LVDS_SINGLE_SCREEN_DOUBLE_CHANNEL

enum DISPLAY_OUTMODE
{
    DISPALY_OUTMODE_RGB888 = 0,
    DISPALY_OUTMODE_LVDS_SINGLE_SCREEN_SINGLE_CHANNEL,
    DISPALY_OUTMODE_LVDS_DOUBLE_SCREEN_SINGLE_CHANNEL,
    DISPALY_OUTMODE_LVDS_SINGLE_SCREEN_DOUBLE_CHANNEL,
    DISPALY_OUTMODE_MIPI,
    DISPALY_OUTMODE_END,
};

//typedef struct
//{
//    uint32_t DISPLAY_OUTPUT_Mode;           /* display output mode */
//    uint32_t DISPLAY_COLOR_Mode;            /* display color mode */
//    uint32_t DISPLAY_CHANNEL0_Status;       /* display channel0 enable or disable */
//    uint32_t DISPLAY_CHANNEL1_Status;       /* display channel1 enable or disable */
//    uint32_t DISPLAY_ENLARGE_Status;        /* display enlarge enable or disable */
//    uint32_t DISPLAY_UPDATERAM_Status;      /* display update ram enable or disable */
//    uint32_t DISPLAY_VS_Invert;             /* display vs invert enable or disable */
//    uint32_t DISPLAY_HS_Invert;             /* display hs invert enable or disable */
//    uint32_t DISPLAY_CLK_Invert;            /* display clk invert enable or disable */
//} DISPLAY_InitTypeDef;

//typedef struct
//{
//    __IO uint32_t CR;
//    __IO uint32_t IER;
//    __IO uint32_t ISR;
//    uint32_t  RESERVED0[1];
//    __IO uint32_t PR1;
//    __IO uint32_t PR2;
//    __IO uint32_t PR3;
//    __IO uint32_t PR4;
//    __IO uint32_t FTB;
//    uint32_t  RESERVED1[2];
//    __IO uint32_t PAR0;
//    __IO uint32_t FVW;
//    __IO uint32_t FHW;
//    uint32_t  RESERVED2[4];
//    __IO uint32_t CAF1;
//    __IO uint32_t CAF2;
//    uint32_t  RESERVED3[1];
//    __IO uint32_t PAR1;
//    __IO uint32_t BLR;
//    __IO uint32_t CH1FTB;
//    uint32_t  RESERVED4[4];
//    __IO uint32_t CH1PR1;
//    __IO uint32_t CH1PR2;
//    __IO uint32_t CH1PR3;
//    __IO uint32_t CH1PR4;
//}   DISPLAY_TypeDef;

typedef struct
{
    __IO uint8_t reg00;
    __IO uint8_t reg01;
    uint8_t  RESERVED0[1];
    __IO uint8_t reg03;
    __IO uint8_t reg04;
    __IO uint8_t reg05;
    __IO uint8_t reg06;
    __IO uint8_t reg07;
    __IO uint8_t reg08;
    uint8_t  RESERVED1[2];
    __IO uint8_t reg0B;
    uint8_t  RESERVED2[5];
    __IO uint8_t reg11;
    uint8_t  RESERVED3[12];
    __IO uint8_t reg1E;
    uint8_t  RESERVED4[1];
}   MIPI_PHY_AR_TypeDef;

typedef struct
{
    __IO uint8_t reg00;
    __IO uint8_t reg01;
    uint8_t  RESERVED0[30];
}   MIPI_PHY_DR_TypeDef;

typedef struct
{
    __IO uint8_t reg00;
    uint8_t  RESERVED0[4];
    __IO uint8_t reg05;
    __IO uint8_t reg06;
    __IO uint8_t reg07;
    __IO uint8_t reg08;
    __IO uint8_t reg09;
    __IO uint8_t reg0A;
    __IO uint8_t reg0B;
    __IO uint8_t reg0C;
    uint8_t  RESERVED1[3];
    __IO uint8_t reg10;
    __IO uint8_t reg11;
    __IO uint8_t reg12;
    uint8_t  RESERVED2[6];
    __IO uint8_t reg19;
    uint8_t  RESERVED3[6];
}   MIPI_PHY_Lane_TypeDef;

typedef struct
{
    __IO uint8_t reg00;
    __IO uint8_t reg01;
    __IO uint8_t reg02;
    __IO uint8_t reg03;
    __IO uint8_t reg04;
    uint8_t  RESERVED0[6];
    __IO uint8_t reg0B;
    uint8_t  RESERVED1[20];
}   MIPI_PHY_LVDS_TypeDef;

typedef struct
{
    MIPI_PHY_AR_TypeDef AR;
    MIPI_PHY_DR_TypeDef DR;
    MIPI_PHY_Lane_TypeDef Clock;
    MIPI_PHY_Lane_TypeDef Data0;
    MIPI_PHY_Lane_TypeDef Data1;
    MIPI_PHY_Lane_TypeDef Data2;
    MIPI_PHY_Lane_TypeDef Data3;
    MIPI_PHY_LVDS_TypeDef CH0;
    MIPI_PHY_LVDS_TypeDef CH1;
}   MIPI_PHY_TypeDef;

//#define DISPLAY_BASE                    0x50006000
//#define DISPLAY                         ((DISPLAY_TypeDef *) DISPLAY_BASE)

//control display mode
//#define DISPLAY_MODE_RGB                0x0
//#define DISPLAY_MODE_LVDS               0x80000000

//control color mode
#define DISPLAY_CH1_COLOR_RGBA8888          0x0
#define DISPLAY_CH1_COLOR_RGB565            0x40000
#define DISPLAY_CH1_COLOR_RGB888            0x80000
#define DISPLAY_CH1_COLOR_SFBC              0xC0000
#define DISPLAY_CH1_COLOR_Y8                0x100000

//control enlarge enable
#define DISPLAY_CH1_DITHER_ENABLE          0x20000
#define DISPLAY_CH1_DITHER_DISABLE         0x0

////control update ram
//#define DISPLAY_CH1_UPDATERAM_ENABLE        0x10000
//#define DISPLAY_CH1_UPDATERAM_DISABLE       0x0
//
////control vs invert
//#define DISPLAY_CH1_VS_INVERT_ENABLE        0x8000
//#define DISPLAY_CH1_VS_INVERT_DISABLE       0x0
//
////control hs invert
//#define DISPLAY_CH1_HS_INVERT_ENABLE        0x4000
//#define DISPLAY_CH1_HS_INVERT_DISABLE       0x0
//
////control clk invert
//#define DISPLAY_CH1_CLK_INVERT_ENABLE       0x2000
//#define DISPLAY_CH1_CLK_INVERT_DISABLE      0x0

//control color mode
#define DISPLAY_COLOR_RGBA8888          0x0
#define DISPLAY_COLOR_RGB565            0x400
#define DISPLAY_COLOR_RGB888            0x800
#define DISPLAY_COLOR_SFBC              0xC00
#define DISPLAY_COLOR_Y8                0x1000

//control channel0 enable
//#define DISPLAY_CHANNEL0_ENABLE         0x100
//#define DISPLAY_CHANNEL0_DISABLE        0x0

//control channel1 enable
//#define DISPLAY_CHANNEL1_ENABLE         0x80
//#define DISPLAY_CHANNEL1_DISABLE        0x0

//control enlarge enable
//#define DISPLAY_ENLARGE_ENABLE          0x20
//#define DISPLAY_ENLARGE_DISABLE         0x0

//control update ram
//#define DISPLAY_UPDATERAM_ENABLE        0x10
//#define DISPLAY_UPDATERAM_DISABLE       0x0

//control vs invert
//#define DISPLAY_VS_INVERT_ENABLE        0x8
//#define DISPLAY_VS_INVERT_DISABLE       0x0

//control hs invert
//#define DISPLAY_HS_INVERT_ENABLE        0x4
//#define DISPLAY_HS_INVERT_DISABLE       0x0

//control clk invert
//#define DISPLAY_CLK_INVERT_ENABLE       0x2
//#define DISPLAY_CLK_INVERT_DISABLE      0x0

//control display enable
#define DISPLAY_ENABLE                  0x1
#define DISPLAY_DISABLE                 0x0

//interruptEnable
#define DISPLAY_IT_PFDD                 DISPLAY_DRAW_DONE_INT_ENABLE
#define DISPLAY_IT_PREF                 DISPLAY_FIFO_ERROR_INT_ENABLE
//
///**
//  * @}
//  */
//
//void DISPLAY_Init(DISPLAY_InitTypeDef* DISPLAY_InitStruct);
//void DISPLAY_StructInit(DISPLAY_InitTypeDef* DISPLAY_InitStruct);
//void DISPLAY_PLLCmd(FunctionalState NewState);
void DISPLAY_Cmd(FunctionalState NewState);
//void DISPLAY_ITConfig(uint32_t DISPLAY_IT, FunctionalState NewState);
ITStatus DISPLAY_GetITStatus(uint32_t DISPLAY_IT);
void DISPLAY_ClearITStatus(uint32_t DISPLAY_IT);
void DISPLAY_SetChannel0Address(uint32_t FrameBaseAddress);
void DISPLAY_SetChannel1Address(uint32_t FrameBaseAddress);
uint32_t DISPLAY_GetChannel0Address(void);
uint32_t DISPLAY_GetChannel1Address(void);
//void DISPLAY_SetParam(uint16_t Hpixels, uint16_t HSyncPW, uint16_t HFnPrch, uint16_t HBkPrch,
//                                                 uint16_t VLines, uint16_t VSyncPW, uint16_t VFnPrch, uint16_t VBkPrch);
void DISPLAY_SetPriParamForRotate(void);
//void DISPLAY_SetContrast(uint32_t contrast);
//void DISPLAY_SetBright(uint32_t bright);
//void DISPLAY_SetSaturability(uint32_t saturability);
void DISPLAY_SwapRB(u8 ahmiScene);
uint32_t SetDisplayContrast(uint32_t contrast);
uint32_t SetDisplayBrightness(uint32_t bright);
uint32_t SetDisplaySaturation(uint32_t saturation);

void InitDisplay(void);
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
//                    );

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
                    );

#ifdef __cplusplus
}
#endif

#endif /* __GC90x_DISPLAY_H */
