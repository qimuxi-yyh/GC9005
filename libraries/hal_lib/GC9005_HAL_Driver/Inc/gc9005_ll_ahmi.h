/**
  ******************************************************************************
  * @file    gc9005_ll_ahmi.h
  * @author  MCD Application Team
  * @version V3.5.0
  * @date    11-March-2011
  * @brief   This file contains all the functions prototypes for the LL_AHMI 
  *          firmware library.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef _GC9005_LL_AHMI_H_
#define _GC9005_LL_AHMI_H_

#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include <gc90xx_hal_def.h>

#ifdef HAL_AHMI_MODULE_ENABLED
/** @addtogroup GC90x_StdPeriph_Driver
  * @{
  */

/** @addtogroup LL_AHMI
  * @{
  */ 

/** @defgroup AHMI_Exported_Types
  * @{
  */ 

/** 
  * @brief  LL_AHMI Init Structure definition  
  */
typedef struct _AHMI_InitTypeDef
{
    uint32_t OUTPUT_Rotation;   /* output rotation angle */
    uint8_t XDIR_StartTile;     /* X direction of start tile */
    uint8_t YDIR_StartTile;     /* Y direction of start tile */
    uint8_t XDIR_EndTile;       /* X direction of end tile */
    uint8_t YDIR_EndTile;       /* Y direction of end tile */
    uint32_t MAX_SB;            /* maximum elements of source buffer */
    uint32_t SB_BASE;           /* source buffer base address */
    uint32_t FB_BASE;           /* frame buffer base address */
    uint16_t FRAME_Width;       /* frame width */
    uint16_t FRAME_Hight;       /* frame hight */
    uint32_t OUTPUT_FORMAT;     /*the format of output, 0 is rgb 565 and 1 is rgb 8888*/
} LL_AHMI_InitTypeDef;

typedef struct
{
    uint32_t SIR;
    uint32_t DV;
    uint32_t CT;
    uint32_t SR;
    uint32_t STR;
    uint32_t IMR;
    uint32_t ORR;
    uint32_t DTBR;
    uint32_t MER;
    uint32_t SBR;
    uint32_t FBR;
    uint32_t INTERRUPT;
    uint32_t FSR;
    uint32_t OUTPUTFORMAT;
    uint32_t  RESERVED1[10];
    uint32_t RCR0;
    uint32_t RCR1;
    uint32_t  RESERVED2[2];
    uint32_t DIR0;
    uint32_t DIR1;
    uint32_t  RESERVED3[2];
    uint32_t CCLR0;
    uint32_t CCUR0;
    uint32_t CCLR1;
    uint32_t CCUR1;
    uint32_t  RESERVED4[4];
    uint32_t DPCLR0;
    uint32_t DPCUR0;
    uint32_t DPCLR1;
    uint32_t DPCUR1;
    uint32_t  RESERVED5[4];
    uint32_t EWC;           //enable window cut
    uint32_t WCP0;          //cut window coordinate p0 {x0,y0}, 1.11.4
    uint32_t WCP1;          //cut window coordinate p1 {x1,y1}, 1.11.4
    uint32_t WCP2;          //cut window coordinate p2 {x2,y2}, 1.11.4
    uint32_t WCP3;          //cut window coordinate p3 {x3,y3}, 1.11.4
    uint32_t YW;            //rgb to y weight
} LL_AHMI_TypeDef;

#define LL_AHMI_BASE   0x50005000
#define LL_AHMI        ((LL_AHMI_TypeDef *) LL_AHMI_BASE)

/* gate clock mask */
#define LL_AHMI_GATECLOCK_EN                            ((uint32_t)0x10000000)
#define LL_AHMI_GATECLOCK_DIS                           ((uint32_t)0xefffffff)

/* output rotation mask */
#define LL_AHMI_OUTPUT_ROTATION_MASK                    ((uint32_t)0xfffffffc)

/**
  * @}
  */

#ifndef TILESIZE
#define TILESIZE 16         //the size of TILE
#endif /* TILESIZE */
/** @defgroup AHMI_Exported_Constants
  * @{
  */ 

/** @defgroup ahmi core number 
    * @{
    */

#define LL_AHMI_CORE0                       ((uint8_t)0x00)
#define LL_AHMI_CORE1                       ((uint8_t)0x01)
#define LL_AHMI_IS_CORE(CORE)          (((CORE) == LL_AHMI_CORE0) || \
                                        ((CORE) == LL_AHMI_CORE1))

/**
    *   @}
    */

/** @defgroup ahmi interrupt status
    * @{
    */

#define LL_AHMI_ST_ALTOR32_DONE             ((uint32_t)0x80000000)      /* altor32 done status mask */
#define LL_AHMI_ST_DC_RDOVER                ((uint32_t)0x00000008)      /* dram cache read time over status mask */
#define LL_AHMI_ST_SB_ENF                   ((uint32_t)0x00000004)      /* source buffer ending not found status mask */
#define LL_AHMI_ST_SB_RDOVER                ((uint32_t)0x00000002)      /* source buffer read time over status mask */
#define LL_AHMI_ST_DRAW_DONE                ((uint32_t)0x00000001)      /* drawing done status mask */
#define LL_AHMI_IS_STATUS(STATUS)   (((STATUS) == LL_AHMI_ST_ALTOR32_DONE) || \
                                    ((STATUS) == LL_AHMI_ST_DC_RDOVER) || \
                                    ((STATUS) == LL_AHMI_ST_SB_ENF) || \
                                    ((STATUS) == LL_AHMI_ST_SB_RDOVER) || \
                                    ((STATUS) == LL_AHMI_ST_DRAW_DONE))

/**
    *   @}
    */

/** @defgroup ahmi interrupt
    * @{
    */

#define LL_AHMI_IT_INTERRUPT_EN             ((uint32_t)0x80000000)      /* dram cache read time over interrupt */
#define LL_AHMI_IT_DC_RDOVER                ((uint32_t)0x00000008)      /* dram cache read time over interrupt */
#define LL_AHMI_IT_SB_ENF                   ((uint32_t)0x00000004)      /* source buffer ending not found interrupt */
#define LL_AHMI_IT_SB_RDOVER                ((uint32_t)0x00000002)      /* source buffer read time over interrupt */
#define LL_AHMI_IT_DRAW_DONE                ((uint32_t)0x00000001)      /* drawing done interrupt */
#define LL_AHMI_IS_IT(IT)          (((IT) == LL_AHMI_IT_INTERRUPT_EN) || \
                                    ((IT) == LL_AHMI_ST_DC_RDOVER) || \
                                    ((IT) == LL_AHMI_ST_SB_ENF) || \
                                    ((IT) == LL_AHMI_ST_SB_RDOVER) || \
                                    ((IT) == LL_AHMI_ST_DRAW_DONE))

/**
    *   @}
    */

/** @defgroup ahmi output rotation angle 
    * @{
    */

#define LL_AHMI_DEGREE0                                 ((uint32_t)0x00000000)      /* 0 degree */
#define LL_AHMI_DEGREE90                                ((uint32_t)0x00000001)      /* 90 degree */
#define LL_AHMI_DEGREE180                               ((uint32_t)0x00000002)      /* 180 degree */
#define LL_AHMI_DEGREE270                               ((uint32_t)0x00000003)      /* 270 degree */
#define LL_AHMI_IS_OUTPUT_ROTATION(ROTATION)   (((ROTATION) == LL_AHMI_DEGREE0) || \
                                                ((ROTATION) == LL_AHMI_DEGREE90) || \
                                                ((ROTATION) == LL_AHMI_DEGREE180) || \
                                                ((ROTATION) == LL_AHMI_DEGREE270))

/**
    *   @}
    */


/** @defgroup ahmi output format
    * @{
    */

#define LL_AHMI_OUTPUTFORMAT_RGBA8888                                                       ((uint32_t)0x00000000)
#define LL_AHMI_OUTPUTFORMAT_RGB565                                                         ((uint32_t)0x00000001)
#define LL_AHMI_OUTPUTFORMAT_RGB888                                                         ((uint32_t)0x00000002)
#define LL_AHMI_OUTPUTFORMAT_SFBC                                                           ((uint32_t)0x00000003)
#define LL_AHMI_OUTPUTFORMAT_Y8                                                             ((uint32_t)0x00000004)


/**
    *   @}
    */


/** @defgroup   core drawing information
    *   @{
    */

#define LL_AHMI_INF_CORE_EN                             ((uint32_t)0x80000000)      /* core enable status */
#define LL_AHMI_INF_CORE_RASTER_BUSY                    ((uint32_t)0x00000004)      /* core raster busy status */
#define LL_AHMI_INF_CORE_RASTER_DONE                    ((uint32_t)0x00000002)      /* core raster done status */
#define LL_AHMI_INF_CORE_TB_DONE                        ((uint32_t)0x00000001)      /* core TB done status */
#define LL_AHMI_IS_CORE_INF(INF)               (((INF) == LL_AHMI_INF_CORE_EN) || \
                                                ((INF) == LL_AHMI_INF_CORE_RASTER_BUSY) || \
                                                ((INF) == LL_AHMI_INF_CORE_RASTER_DONE) || \
                                                ((INF) == LL_AHMI_INF_CORE_TB_DONE))

/**
    *   @}
    */

void LL_AHMI_Init(LL_AHMI_InitTypeDef* AHMI_InitStruct);
void LL_AHMI_CoreCmd(uint8_t COREx, FunctionalState NewState);
void LL_AHMI_Reset(void);
void DramCache_Reset(void);
void LL_AHMI_StructInit(LL_AHMI_InitTypeDef* AHMI_InitStruct);
uint8_t LL_AHMI_GetStatus(uint32_t AHMI_Status);
void LL_AHMI_ITConfig(uint32_t AHMI_IT, FunctionalState NewState);
void LL_AHMI_InterruptConfig(FunctionalState NewState);
uint8_t LL_AHMI_GetITStatus(uint32_t AHMI_Status);
void LL_AHMI_ClearITStatus(uint32_t AHMI_IT);
void LL_AHMI_SetRot(uint32_t Rotation);
void LL_AHMI_WaitDrawDone(void);
uint32_t LL_AHMI_GetCoreCallCount(uint8_t Corex);
void LL_AHMI_SetCoreCallCount(uint8_t Corex, uint32_t count);
FlagStatus LL_AHMI_GetCoreDrawStatus(uint8_t Corex, uint32_t Information);
void LL_AHMI_SetWindowCoordinate(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t x3, int16_t y3);
void LL_AHMI_Config(void);
void LL_AHMI_SetGpeCmd(FunctionalState NewState);

/* ---- one-line interfaces as static inline ---- */

static inline void LL_AHMI_DeInit(void)
{
    LL_AHMI->SIR = 0;
}

static inline void LL_AHMI_SetSBAddress(uint32_t address)
{
    LL_AHMI->SBR = address;
}

static inline void LL_AHMI_SetFBAddress(uint32_t address)
{
    LL_AHMI->FBR = address;
}

static inline void LL_AHMI_GateClockEnable(void)
{
    LL_AHMI->CT |= LL_AHMI_GATECLOCK_EN;
}

static inline void LL_AHMI_GateClockDisable(void)
{
    LL_AHMI->CT &= LL_AHMI_GATECLOCK_DIS;
}

static inline uint32_t LL_AHMI_GetRot(void)
{
    return (LL_AHMI->ORR & (~LL_AHMI_OUTPUT_ROTATION_MASK));
}

static inline void LL_AHMI_TileBox(uint8_t XStart, uint8_t YStart, uint8_t XEnd, uint8_t YEnd)
{
    LL_AHMI->DTBR = (uint32_t)(XStart | YStart << 8 | XEnd << 16 | YEnd << 24);
}

static inline void LL_AHMI_SetSBSize(uint32_t Size)
{
    LL_AHMI->MER = Size;
}

static inline uint8_t LL_AHMI_GetDrawDoneFlag(void)
{
    return (LL_AHMI->STR & 0x1);
}

static inline uint32_t LL_AHMI_GetSBAdress(void)
{
    return LL_AHMI->SBR;
}

static inline void LL_AHMI_SetOutputFormat(uint32_t format)
{
    LL_AHMI->OUTPUTFORMAT = format;
}

static inline uint32_t LL_AHMI_GetOutputFormat(void)
{
    return LL_AHMI->OUTPUTFORMAT;
}

static inline void LL_AHMI_SetFSize(uint16_t Width, uint16_t Height)
{
    LL_AHMI->FSR = (uint32_t)(Width | Height << 16);
}

static inline void LL_AHMI_DisableWindowCut(void)
{
    LL_AHMI->EWC = 0;
}

static inline uint32_t LL_AHMI_GetLowerBusyCount(uint8_t Corex)
{
    return (Corex == LL_AHMI_CORE0) ? LL_AHMI->CCLR0 : LL_AHMI->CCLR1;
}

static inline uint32_t LL_AHMI_GetUpperBusyCount(uint8_t Corex)
{
    return (Corex == LL_AHMI_CORE0) ? LL_AHMI->CCUR0 : LL_AHMI->CCUR1;
}

static inline uint32_t LL_AHMI_GetLowerDrawCount(uint8_t Corex)
{
    return (Corex == LL_AHMI_CORE0) ? LL_AHMI->DPCLR0 : LL_AHMI->DPCLR1;
}

static inline uint32_t LL_AHMI_GetUpperDrawCount(uint8_t Corex)
{
    return (Corex == LL_AHMI_CORE0) ? LL_AHMI->DPCUR0 : LL_AHMI->DPCUR1;
}

#endif /* HAL_AHMI_MODULE_ENABLED */

#ifdef __cplusplus
}
#endif

#endif /* _GC9005_LL_AHMI_H_ */
/**
  * @}
  */ 

/**
  * @}
  */ 

/**
  * @}
  */ 

/************************END OF FILE****/
