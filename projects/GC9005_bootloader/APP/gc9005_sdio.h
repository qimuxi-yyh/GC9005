// See LICENSE for license details.
#include <stdio.h>
#include "gc9005.h"

#ifndef GC9005_SDIO_H
#define GC9005_SDIO_H

#define     __IO    volatile             /*!< Defines 'read / write' permissions              */

/* 0: PB25-PB31 */
#define SDIO_GPIO_SELECTION_0                       (0)
/* 1: PB16-PB22 */
#define SDIO_GPIO_SELECTION_1                       (1)
/* 2: PC10-PC16 */
#define SDIO_GPIO_SELECTION_2                       (2)
/* 3: PC25-PC31 */
#define SDIO_GPIO_SELECTION_3                       (3)
/* 4: PD20-PD26 */
#define SDIO_GPIO_SELECTION_4                       (4)

#define SDIO_WAIT_CMD_TIMEOUT                       (0x200000)



typedef struct
{
	__IO uint32_t HRS00;  
	__IO uint32_t HRS01;  
	__IO uint32_t HRS02;  
	__IO uint32_t HRS03;
	__IO uint32_t HRS04;
	__IO uint32_t HRS05;
	__IO uint32_t HRS06;
	__IO uint32_t HRS07;
	__IO uint32_t HRS08;
	__IO uint32_t HRS09;
	__IO uint32_t HRS10;
	__IO uint32_t HRS11;
	__IO uint32_t HRS12;
	__IO uint32_t HRS13;
	__IO uint32_t HRS14;
	__IO uint32_t HRS15;
	__IO uint32_t HRS16;
	__IO uint32_t HRS17;
	__IO uint32_t HRS18;
	__IO uint32_t HRS19;
	__IO uint32_t HRS20;
	__IO uint32_t HRS21;
	__IO uint32_t HRS22;
	__IO uint32_t HRS23; 
	__IO uint32_t HRS24; 
	__IO uint32_t HRS25;  
	__IO uint32_t HRS26; 
	__IO uint32_t HRS27;
	__IO uint32_t HRS28;
	__IO uint32_t HRS29;
	__IO uint32_t HRS30; 
	__IO uint32_t HRS31;
	__IO uint32_t HRS32;
	__IO uint32_t HRS33;
	__IO uint32_t HRS34;
	__IO uint32_t HRS35;
	__IO uint32_t HRS36;
	__IO uint32_t HRS37;
	__IO uint32_t HRS38;
	__IO uint32_t HRS39;
	__IO uint32_t HRS40;
	__IO uint32_t HRS41;
	__IO uint32_t HRS42;
	__IO uint32_t HRS43;
} SDIOHRSCFG_TypeDef;

typedef struct
{
	__IO uint32_t SRS00;  
	__IO uint32_t SRS01;  
	__IO uint32_t SRS02;  
	__IO uint32_t SRS03;
	__IO uint32_t SRS04;
	__IO uint32_t SRS05;
	__IO uint32_t SRS06;
	__IO uint32_t SRS07;
	__IO uint32_t SRS08;
	__IO uint32_t SRS09;
	__IO uint32_t SRS10;
	__IO uint32_t SRS11;
	__IO uint32_t SRS12;
	__IO uint32_t SRS13;
	__IO uint32_t SRS14;
	__IO uint32_t SRS15;
	__IO uint32_t SRS16;
	__IO uint32_t SRS17;
	__IO uint32_t SRS18;
	__IO uint32_t SRS19;
	__IO uint32_t SRS20;
	__IO uint32_t SRS21;
	__IO uint32_t SRS22;
	__IO uint32_t SRS23; 
	__IO uint32_t SRS24; 
	__IO uint32_t SRS25;  
	__IO uint32_t SRS26; 
	__IO uint32_t SRS27;
	__IO uint32_t Reserved[28];
	__IO uint32_t SRS56;
} SDIOSRSCFG_TypeDef;

typedef struct
{
	__IO uint32_t CRS63;
} SDIOCRSCFG_TypeDef;


//#define SDIO_BASE		(0x41002000)
#define SDIO_HRS_BASE		SDIO_BASE

#undef SDIO_SRS0_BASE
#define SDIO_SRS0_BASE		(SDIO_BASE + 0x100)

#define SDIO_CRS_BASE		(SDIO_SRS0_BASE + 0xFC)

#undef SDIO_Host
#define SDIO_Host		((SDIOHRSCFG_TypeDef *) SDIO_BASE)


#undef SDIO_Slot0
#define SDIO_Slot0		((SDIOSRSCFG_TypeDef *) SDIO_SRS0_BASE)

#define SDIO_CRS		((SDIOCRSCFG_TypeDef *) SDIO_CRS_BASE)


#define SDIO_CMDTYPE_ABORT	(0xC00000)
#define SDIO_CMDTYPE_RESUME	(0x800000)
#define SDIO_CMDTYPE_SUSPEND	(0x400000)
#define SDIO_CMDTYPE_NORMAL	(0x000000)

#define SDIO_INDEXCHECK_ENABLE    (0x100000)
#define SDIO_INDEXCHECK_DISABLE   (0x000000)

#define SDIO_CRCCHECK_ENABLE    (0x80000)
#define SDIO_CRCCHECK_DISABLE   (0x00000)

#define SDIO_DATAPRESENT_ENABLE		(0x200000)
#define SDIO_DATAPRESENT_DISABLE	(0x000000)

#define SDIO_RESTYPE_48BIT_BUSY	(0x30000)
#define SDIO_RESTYPE_48BIT	(0x20000)
#define SDIO_RESTYPE_138BIT	(0x10000)
#define SDIO_RESTYPE_NO		(0x00000)

#define SDIO_MULTIBLOCK_MULTI	(0x20)
#define SDIO_MULTIBLOCK_SINGLE	(0x00)

#define SDIO_DATADIRECTION_READ		(0x10)
#define SDIO_DATADIRECTION_WRITE	(0x00)

#define SDIO_AUTOCMD_CMD23	(0x8)
#define SDIO_AUTOCMD_CMD12	(0x4)
#define SDIO_AUTOCMD_NO		(0x0)

#define SDIO_BLOCKCOUNT_ENABLE	(0x2)
#define SDIO_BLOCKCOUNT_DISABLE	(0x0)

#define SDIO_DMA_ENABLE		(0x1)
#define SDIO_DMA_DISABLE	(0x0)

#define SDIO_USEPARA2_ENABLE	(0x01)
#define SDIO_USEPARA2_DISABLE	(0x00)

#define SDIO_SLOT0		(0x0)
#define SDIO_SLOT1		(0x1)

#define SDIO_CMD_BUSY		(0x1)
#define SDIO_DAT_BUSY		(0x2)
#define SDIO_CMD_DAT_BUSY	(0x3)

#define SDIO_READRESPONSE_48BIT		(0x1)
#define SDIO_READRESPONSE_138BIT	(0x2)
#define SDIO_READRESPONSE_48BIT_AUTO	(0x3)

#define SDIO_CARD_OCRMASK		(0x00FFFF00)
#define SDIO_CARD_MEMPRESENTMASK	(0x08000000)
#define SDIO_CARD_MEMPRESENT_SDIO	(0x00000000)
#define SDIO_CARD_MEMPRESENT_COMBO	(0x08000000)
#define SDIO_HOST_SUPPORT_OCR		(0x00300000)

#define SDIO_CARD_STATUSREADYMASK	(0x80000000)
#define SDIO_CARD_NUMOFFUNCTIONMASK	(0x70000000)

#define SDIO_CARD_OCR_S18R		(0x1000000)

#define SDIO_INTSTATUS_DATATIMEOUT	(0x100000)
#define SDIO_INTSTATUS_COMMANDINDEXERR	(0x80000)
#define SDIO_INTSTATUS_COMMANDENDBITERR	(0x40000)
#define SDIO_INTSTATUS_COMMANDCRCERR	(0x20000)
#define SDIO_INTSTATUS_COMMANDTIMEOUT	(0x10000)
#define SDIO_INTSTATUS_BUFFERREAD	(0x00020)
#define SDIO_INTSTATUS_BUFFERWRITE	(0x00010)
#define SDIO_INTSTATUS_TRANSFERCOMPLETE	(0x00002)

#define SDI0_CARD_SD_SDSC		(0x01)
#define SDI0_CARD_SD_SDHC_SDXC		(0x02)
#define SDI0_CARD_COMBO_SDSC		(0x03)
#define SDI0_CARD_COMBO_SDHC_SDXC	(0x04)
#define SDI0_CARD_SDIO_ONLY		(0x05)

#define SDIO_CARDSTATUS_IDLE		(0x0000)
#define SDIO_CARDSTATUS_READY		(0x0200)
#define SDIO_CARDSTATUS_IDENT		(0x0400)
#define SDIO_CARDSTATUS_STBY		(0x0600)
#define SDIO_CARDSTATUS_TRAN		(0x0800)
#define SDIO_CARDSTATUS_DATA		(0x0A00)
#define SDIO_CARDSTATUS_RCV		(0x0C00)
#define SDIO_CARDSTATUS_PRG		(0x0E00)
#define SDIO_CARDSTATUS_DIS		(0x1000)
#define SDIO_CARDSTATUS_MASK		(0x1E00)

typedef struct
{
    uint32_t cmd;
    uint32_t cmdType;
    uint32_t dataPresent;
    uint32_t indexCheck;
    uint32_t CRCCheck;
    uint32_t ResType;
    uint32_t multiBlock;
    uint32_t dataDirection;
    uint32_t autoCMD;
    uint32_t blockCountEnable;
    uint32_t DMAEnable;
    uint32_t para1;
    uint32_t para2;
    uint32_t usePara2;
}SDIO_CMDInfo;

uint32_t SDCardSDIO_CheckInsert(uint8_t slot);
uint32_t sdio_ReadSingleBlockAPI(uint32_t slotID, uint8_t* pdata, uint32_t sector);
uint32_t sdio_WriteSingleBlockAPI(uint32_t slotID, uint8_t* pdata, uint32_t sector);
void sdio_HostInit(void);
void sdio_HostDeinit(void);
uint32_t sdio_CheckSlot(uint32_t slotID);
void sdio_SlotInit(uint32_t slotID);
void sdio_SlotConfigClock(uint32_t slotID, uint32_t div);
void sdio_SlotEnableClock(uint32_t slotID);
void sdio_ReadResponse(uint32_t slotID, uint32_t resType, uint32_t* pdata);
uint32_t sdio_WaitCMDExe(uint32_t slotID, uint32_t * pstatus);
void sdio_CleanIntStatus(uint32_t slotID, uint32_t status);
uint32_t sdio_SendCMD(uint32_t slotID, SDIO_CMDInfo* cmdInfo);
uint32_t sdio_GetCard(uint32_t slotID);
uint32_t sdio_InitCard(uint32_t slotID);
uint32_t sdio_WaitResponse(uint32_t slotID);
//uint32_t sdio_ReadSingleBlock(uint32_t slotID, uint8_t* pdata, uint32_t sector);
uint32_t sdio_ReadSingleBlock(uint32_t slotID, uint8_t* pdata, uint32_t sector, uint32_t CardBlockLen, uint32_t CardRCA, uint32_t CardMainType);
uint32_t sdio_ReadMultiBlock(uint32_t slotID, uint8_t* pdata, uint32_t sector, uint32_t count);
uint32_t sdio_WriteSingleBlock(uint32_t slotID, uint8_t* pdata, uint32_t sector, uint32_t CardBlockLen, uint32_t CardRCA, uint32_t CardMainType);
uint32_t sdio_ReadData(uint32_t slotID, uint8_t* pdata);

#endif

