// See LICENSE for license details.

#include "gc9005_sdio.h"
#include "gc90xx_hal.h"

#ifdef CPU0_CODE_IN_SD_CARD
#define SD_CARD_INIT __INIT_STAGE1
#else
#define SD_CARD_INIT
#endif

uint32_t CardMainType = 0;
uint32_t CardRCA = 0;
uint32_t CardBlockLen = 0;
uint32_t CardSpeedClass = 0;
extern uint8_t UPG_u8SdSlot;
extern uint8_t UPG_u8SdGpioSelecton;

void sdio_gpio_init(void)
{
    if(UPG_u8SdSlot == SDIO_SLOT0)
    {
        if(SDIO_GPIO_SELECTION_0 == UPG_u8SdGpioSelecton)
        {
            *(uint32_t *)(0x40005064) &= 0xF8FFFFFF;   //PB25 altf sdio slot 0
            *(uint32_t *)(0x40005064) |= 0x06000000;

            *(uint32_t *)(0x40005068) &= 0xF8FFFFFF;   //PB26 altf sdio slot 0
            *(uint32_t *)(0x40005068) |= 0x06000000;

            *(uint32_t *)(0x4000506C) &= 0xF8FFFFFF;   //PB27 altf sdio slot 0
            *(uint32_t *)(0x4000506C) |= 0x06000000;

            *(uint32_t *)(0x4000507C) &= 0xF8FFFFFF;   //PB31 altf sdio slot 0
            *(uint32_t *)(0x4000507C) |= 0x06000000;
        }
        else if(SDIO_GPIO_SELECTION_1 == UPG_u8SdGpioSelecton)
        {
            *(uint32_t *)(0x40005040) &= 0xF8FFFFFF;   //PB16 altf sdio slot 0
            *(uint32_t *)(0x40005040) |= 0x03000000;

            *(uint32_t *)(0x40005044) &= 0xF8FFFFFF;   //PB17 altf sdio slot 0
            *(uint32_t *)(0x40005044) |= 0x03000000;

            *(uint32_t *)(0x40005048) &= 0xF8FFFFFF;   //PB18 altf sdio slot 0
            *(uint32_t *)(0x40005048) |= 0x03000000;

            *(uint32_t *)(0x40005058) &= 0xF8FFFFFF;   //PB22 altf sdio slot 0
            *(uint32_t *)(0x40005058) |= 0x03000000;
        }
        else if(SDIO_GPIO_SELECTION_2 == UPG_u8SdGpioSelecton)
        {
            *(uint32_t *)(0x40107028) &= 0xF8FFFFFF;   //PC10 altf sdio slot 0
            *(uint32_t *)(0x40107028) |= 0x02000000;

            *(uint32_t *)(0x4010702C) &= 0xF8FFFFFF;   //PC11 altf sdio slot 0
            *(uint32_t *)(0x4010702C) |= 0x02000000;

            *(uint32_t *)(0x40107030) &= 0xF8FFFFFF;   //PC12 altf sdio slot 0
            *(uint32_t *)(0x40107030) |= 0x02000000;

            *(uint32_t *)(0x40107040) &= 0xF8FFFFFF;   //PC16 altf sdio slot 0
            *(uint32_t *)(0x40107040) |= 0x02000000;
        }
        else
        {
            /* If SDIO GPIO config not exist, hold here */
            while(1);
        }
    }

    if(UPG_u8SdSlot == SDIO_SLOT1)
    {
        if(SDIO_GPIO_SELECTION_3 == UPG_u8SdGpioSelecton)
        {
            *(uint32_t *)(0x40107064) &= 0xF8FFFFFF;   //PC25 altf sdio slot 1
            *(uint32_t *)(0x40107064) |= 0x04000000;

            *(uint32_t *)(0x40107068) &= 0xF8FFFFFF;   //PC26 altf sdio slot 1
            *(uint32_t *)(0x40107068) |= 0x04000000;

            *(uint32_t *)(0x4010706C) &= 0xF8FFFFFF;   //PC27 altf sdio slot 1
            *(uint32_t *)(0x4010706C) |= 0x04000000;

            *(uint32_t *)(0x4010707C) &= 0xF8FFFFFF;   //PC31 altf sdio slot 1
            *(uint32_t *)(0x4010707C) |= 0x04000000;
        }
        else if(SDIO_GPIO_SELECTION_4 == UPG_u8SdGpioSelecton)
        {
//            GPIO_InitTypeDef initStruct;
//            HAL_GPIO_StructInit(&initStruct);
//            initStruct.Pin = GPIO_PIN_20 | GPIO_PIN_21 | GPIO_PIN_22 | GPIO_PIN_26;
//            initStruct.Alternate = GPIO_AF3;
//            HAL_GPIO_Init(GPIOD, &initStruct);

            *(uint32_t *)(0x40108050) &= 0xF8FFFFFF;   //PD20 altf sdio slot 1
            *(uint32_t *)(0x40108050) |= 0x03000000;

            *(uint32_t *)(0x40108054) &= 0xF8FFFFFF;   //PD21 altf sdio slot 1
            *(uint32_t *)(0x40108054) |= 0x03000000;

            *(uint32_t *)(0x40108058) &= 0xF8FFFFFF;   //PD22 altf sdio slot 1
            *(uint32_t *)(0x40108058) |= 0x03000000;

            *(uint32_t *)(0x40108068) &= 0xF8FFFFFF;   //PD26 altf sdio slot 1
            *(uint32_t *)(0x40108068) |= 0x03000000;
        }
        else
        {
            /* If SDIO GPIO config not exist, hold here */
            while(1);
        }
    }
}


void sdio_gpio_deinit(void)
{
    if(UPG_u8SdSlot == SDIO_SLOT0)
    {
        if(SDIO_GPIO_SELECTION_0 == UPG_u8SdGpioSelecton)
        {
            *(uint32_t *)(0x40005064) = 0x00010000;   //reset PB25
            *(uint32_t *)(0x40005068) = 0x00010000;   //reset PB26
            *(uint32_t *)(0x4000506C) = 0x00010000;   //reset PB27
            *(uint32_t *)(0x4000507C) = 0x00010000;   //reset PB31
        }
        else if(SDIO_GPIO_SELECTION_1 == UPG_u8SdGpioSelecton)
        {
            *(uint32_t *)(0x40005040) = 0x00010000;   //reset PB16
            *(uint32_t *)(0x40005044) = 0x00010000;   //reset PB17
            *(uint32_t *)(0x40005048) = 0x00010000;   //reset PB18
            *(uint32_t *)(0x40005058) = 0x00010000;   //reset PB22
        }
        else if(SDIO_GPIO_SELECTION_2 == UPG_u8SdGpioSelecton)
        {
            *(uint32_t *)(0x40107028) = 0x00010000;   //reset PC10
            *(uint32_t *)(0x4010702C) = 0x00010000;   //reset PC11
            *(uint32_t *)(0x40107030) = 0x00010000;   //reset PC12
            *(uint32_t *)(0x40107040) = 0x00010000;   //reset PC16
        }
        else
        {
            /* do nothing */
        }
    }

    if(UPG_u8SdSlot == SDIO_SLOT1)
    {
        if(SDIO_GPIO_SELECTION_3 == UPG_u8SdGpioSelecton)
        {
            *(uint32_t *)(0x40107064) = 0x00010000;   //reset PC25
            *(uint32_t *)(0x40107068) = 0x00010000;   //reset PC26
            *(uint32_t *)(0x4010706C) = 0x00010000;   //reset PC27
            *(uint32_t *)(0x4010707C) = 0x00010000;   //reset PC31
        }
        else if(SDIO_GPIO_SELECTION_4 == UPG_u8SdGpioSelecton)
        {
            *(uint32_t *)(0x40108050) = 0x00010000;   //reset PD20
            *(uint32_t *)(0x40108054) = 0x00010000;   //reset PD21
            *(uint32_t *)(0x40108058) = 0x00010000;   //reset PD22
            *(uint32_t *)(0x40108068) = 0x00010000;   //reset PD26
        }
        else
        {
            /* do nothing */
        }
    }
}



uint32_t SDCardSDIO_CheckInsert(uint8_t slot)
{
    uint32_t i = 0;
    uint32_t j = 0;


    /* Enable sdio host clock. */
    *(uint32_t *)(0x41001044) = 0x30001;

    sdio_gpio_init();

    /* Init sdio host. */
    sdio_HostInit();

    if(sdio_CheckSlot(slot))
    {
        sdio_SlotInit(slot);

        for(i = 0; i < 20; i++)
        {
            for(j = 0; j < 100;)
            {
                j++;
            }
        }

        if(sdio_GetCard(slot) == 1)
        {
            return 1;
        }
    }

//    /* reset sdio. */
//    sdio_HostInit();
//
//    /* Disable sdio clock. */
//    *(uint32_t *)(0x41001044) = 0x0;
//
//    /* reset gpio. */
//    sdio_gpio_deinit();

    return 0;
}

uint32_t sdio_ReadSingleBlockAPI(uint32_t slotID, uint8_t* pdata, uint32_t sector)
{
    if(CardBlockLen == 0)
        return 0;

    return sdio_ReadSingleBlock(slotID, pdata, sector, CardBlockLen, CardRCA, CardMainType);
}

uint32_t sdio_WriteSingleBlockAPI(uint32_t slotID, uint8_t* pdata, uint32_t sector)
{
    if(CardBlockLen == 0)
            return 0;
    return sdio_WriteSingleBlock(slotID, pdata, sector, CardBlockLen, CardRCA, CardMainType);
}


void sdio_HostInit(void)
{
    // reset host
    SDIO_Host->HRS00 = 1;

    while(SDIO_Host->HRS00 &= 1);
//    SDIO_Host->HRS01 = 0xEA600;    //48000 * 20
    SDIO_Host->HRS01 = 0x40;    
}

void sdio_HostDeinit(void)
{
    /* Enable sdio host clock. */
    *(uint32_t *)(0x41001044) = 0x30001;

    sdio_HostInit();

    /* Disable sdio host clock. */
    *(uint32_t *)(0x41001044) = 0x0;

    sdio_gpio_deinit();
}

uint32_t sdio_CheckSlot(uint32_t slotID)
{
    uint32_t flag;

/*    flag = SDIO_Host->HRS00;

    if(slotID == SDIO_SLOT0)
    {
        if(flag & 0x10000)
        {
            return 1;
        }
    }

    else if(slotID == SDIO_SLOT1)
    {
        if(flag & 0x20000)
        {
            return 1;
        }
    } */ 
    
   
    if(slotID == SDIO_SLOT0)
    {
        do{
            flag = SDIO_Host->HRS00;
        }while((flag & 0x10000) == 0);

        return 1;
    }
    else if(slotID == SDIO_SLOT1)
    {
        do{
            flag = SDIO_Host->HRS00;
        }while((flag & 0x20000) == 0);

        return 1;
    }   
    
    return 0;
}

void sdio_SlotInit(uint32_t slotID)
{
    SDIOSRSCFG_TypeDef* slot;  
    uint32_t status = 0;
 
    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100)); 

    slot->SRS13 = 0x40;
    slot->SRS14 = 0x40;
}

void sdio_SlotEnableClock(uint32_t slotID)
{
    SDIOSRSCFG_TypeDef* slot;  
    uint32_t status = 0;
 
    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100)); 

   // Enable internal clock
//    slot->SRS11 |= 0xFF001;
//    slot->SRS10 |= 0x4;
    slot->SRS11 |= 0x90101;  //48 / (1 * 2) = 24 MHz, timerout = 2^22 sdmclk

    //check internal clock status
    while((status & 0x2) != 0x2)
    {
         status = slot->SRS11;
    };

    // Enable SD clock
    slot->SRS11 |= 0x04;
}

void sdio_SlotConfigClock(uint32_t slotID, uint32_t div)
{
    SDIOSRSCFG_TypeDef* slot;  
    uint32_t status = 0;
 
    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100)); 

    slot->SRS11 &= 0xFFF0003A;

   // Enable internal clock
//    slot->SRS11 |= 0xFF001;

//    slot->SRS10 |= 0x4;
    div <<= 8;
    div |= 0x90001;
    slot->SRS11 |= div;  //48 / (1 * 2) = 24 MHz, timerout = 2^22 sdmclk

    //check internal clock status
    while((status & 0x2) != 0x2)
    {
         status = slot->SRS11;
    };

    // Enable SD clock
    slot->SRS11 |= 0x04;
}

SD_CARD_INIT  void sdio_ReadResponse(uint32_t slotID, uint32_t resType, uint32_t* pdata)
{
    SDIOSRSCFG_TypeDef* slot;
    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100));

    if(resType == SDIO_READRESPONSE_48BIT)
    {
        *pdata = slot->SRS04;
    }
    else if(resType == SDIO_READRESPONSE_138BIT)
    {
        *pdata = slot->SRS04;
        pdata++;
        *pdata = slot->SRS05;
        pdata++;
        *pdata = slot->SRS06;
        pdata++;
        *pdata = slot->SRS07;
        pdata++;

    }
    else if(resType == SDIO_READRESPONSE_48BIT_AUTO)
    {
        *pdata = slot->SRS07;
    }
}

SD_CARD_INIT uint32_t sdio_WaitCMDExe(uint32_t slotID, uint32_t * pstatus)
{
    SDIOSRSCFG_TypeDef* slot;
    uint32_t status = 0;
    uint32_t timeout = 0;

    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100));
    
    do{
        status = slot->SRS12;
        timeout++;

    }while((status & 0x1) == 0 && (timeout < SDIO_WAIT_CMD_TIMEOUT));

    slot->SRS12 = 1;

    if((status & 0xFFFF0000) || (timeout >= SDIO_WAIT_CMD_TIMEOUT))
    {
        *pstatus = status & 0xFFFFFFFE;
        return 0;
    }
    
    return 1;
}  

uint32_t sdio_WaitCMDWithBusyExe(uint32_t slotID, uint32_t * pstatus)
{
    SDIOSRSCFG_TypeDef* slot;
    uint32_t status = 0;

    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100));
    
    do{
        status = slot->SRS12;

    }while((status & 0x1) == 0);


    //write 1 to clean bit 0
    slot->SRS12 = 1;

    do{
        status = slot->SRS12;

    }while((status & 0x2) == 0);

    slot->SRS12 = 2;

    if(status & 0xFFFF0000)
    {
        *pstatus = status & 0xFFFFFFFC;
        return 0;
    }
    
    return 1;
}  

void sdio_CleanIntStatus(uint32_t slotID, uint32_t status)
{    
    SDIOSRSCFG_TypeDef* slot;

    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100));
    
    slot->SRS12 = status;
}

SD_CARD_INIT uint32_t sdio_SendCMD(uint32_t slotID, SDIO_CMDInfo* cmdInfo)
{
    SDIOSRSCFG_TypeDef* slot;
    uint32_t slotstatus = 3;
    uint32_t tempCMD = 0x000000;
    uint32_t timeout = 0;

    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100));
    
    while((slotstatus & SDIO_CMD_BUSY) && (timeout < SDIO_WAIT_CMD_TIMEOUT))
    {
        slotstatus = slot->SRS09;
        timeout++;
    };
    
    slot->SRS02 = cmdInfo->para1;

    if(cmdInfo->usePara2)
    {
        slot->SRS00 = cmdInfo->para2;
    }

    cmdInfo->cmd <<= 24;
    tempCMD |= cmdInfo->cmd;
    tempCMD |= cmdInfo->cmdType;   
    tempCMD |= cmdInfo->dataPresent; 
    tempCMD |= cmdInfo->indexCheck;
    tempCMD |= cmdInfo->CRCCheck;
    tempCMD |= cmdInfo->ResType; 
    tempCMD |= cmdInfo->multiBlock; 
    tempCMD |= cmdInfo->dataDirection; 
    tempCMD |= cmdInfo->autoCMD; 
    tempCMD |= cmdInfo->blockCountEnable; 
    tempCMD |= cmdInfo->DMAEnable; 
    slot->SRS03 = tempCMD;

    //wait response
/*    slotstatus = slot->SRS09;
    while(slotstatus & SDIO_CMD_BUSY)
    {
        slotstatus = slot->SRS09;
    };  */

/*    slotstatus = slot->SRS12;
    while((slotstatus & 0x01) == 0)
    {
        slotstatus = slot->SRS12;
    };  */

    return 1;
}


uint32_t sdio_GetCard(uint32_t slotID)
{
    SDIOSRSCFG_TypeDef* slot;
    uint32_t status;  
 
    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100)); 

    status = slot->SRS12;   //bit 6

    if(status & 0x40)
    {
        slot->SRS12 = 0x40; //clear status

        status = slot->SRS12;
        if(status != 0)
            return 0;
    }

    status = slot->SRS09;  //bit 16
    if(status & 0x10000)
    {
        slot->SRS13 = 0xFFFFFFFF;
        //slot->SRS14 = 0xFFFFFFFF;
        return 1;
    }

    return 0;
}


uint32_t sdio_InitCard(uint32_t slotID)
{
    SDIOSRSCFG_TypeDef* slot; 
    uint32_t status = 0; 
    uint32_t response[4] = {0};
    uint32_t ocr = 0;
    uint32_t cardReady = 0;
    uint32_t numOfFunc = 0;
    uint32_t flagIO = 0;
    uint32_t flagMEM = 0;
    uint32_t flagF2 = 0;
    uint32_t flagF8 = 0;
    uint32_t flagMP = 0;
    uint32_t flagF5 = 0;
    uint32_t ccs = 0;
    uint32_t cnt = 0;
    uint32_t version = 0;
    SDIO_CMDInfo cmdInfo;
 
    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100)); 

    sdio_SlotConfigClock(slotID, 60);  //48MHz / (600 * 2) = 400KHz

    /* clock on. */
//    // Enable internal clock
//    slot->SRS11 |= 0x1;

//    //check internal clock status
//    while((status & 0x2) != 0x2)
//    {
//         status = slot->SRS11;
//    };

//    // Enable SD clock
//    slot->SRS11 |= 0x4;

    /* power on. */
    slot->SRS10 |= 0xF00;

    //CMD 0
    cmdInfo.cmd = 0;
    cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
    cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
    cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
    cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
    cmdInfo.ResType = SDIO_RESTYPE_NO; 
    cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
    cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
    cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
    cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
    cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
    cmdInfo.para1 = 0;
    cmdInfo.para2 = 0;
    cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

    sdio_SendCMD(slotID, &cmdInfo);

    sdio_WaitCMDExe(slotID, &status);

    //CMD 8
    cmdInfo.cmd = 8;
    cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
    cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
    cmdInfo.indexCheck = SDIO_INDEXCHECK_ENABLE;
    cmdInfo.CRCCheck = SDIO_CRCCHECK_ENABLE;
    cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
    cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
    cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
    cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
    cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
    cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
    cmdInfo.para1 = 0x1AA;
    cmdInfo.para2 = 0;
    cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

    sdio_SendCMD(slotID, &cmdInfo);

    if(sdio_WaitCMDExe(slotID, &status))
    {
        sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);

        flagF8 = 1;
    }
    else
    {
        sdio_CleanIntStatus(slotID, status); 
 
        if(status & SDIO_INTSTATUS_COMMANDTIMEOUT)
        {
            flagF8 = 0;
        }
        else
        {
            return 0;
        }    
    }
    

/*    //CMD 5
    cmdInfo.cmd = 5;
    cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
    cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
    cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
    cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
    cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
    cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
    cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
    cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
    cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
    cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
    cmdInfo.para1 = 0;
    cmdInfo.para2 = 0;
    cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

    sdio_SendCMD(slotID, &cmdInfo); */

    /* Get card type.*/
/*    response[0] = 0;
    if(sdio_WaitCMDExe(slotID, &status))
    {
        sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);

        flagF5 = 1;

        ocr = response[0] & SDIO_CARD_OCRMASK;

        cardReady = response[0] & SDIO_CARD_STATUSREADYMASK;

        numOfFunc = response[0] & SDIO_CARD_NUMOFFUNCTIONMASK;

        numOfFunc >>= 28;

        if((ocr != 0) && (numOfFunc != 0))
        {

            do{
                //CMD 5
                cmdInfo.cmd = 5;
                cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
                cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
                cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
                cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
                cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
                cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
                cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
                cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
                cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
                cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
                cmdInfo.para1 = SDIO_HOST_SUPPORT_OCR;
                cmdInfo.para2 = 0;
                cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

                sdio_SendCMD(slotID, &cmdInfo);

                if(sdio_WaitCMDExe(slotID, &status))
                {
                    sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);

                    cardReady = response[0] & SDIO_CARD_STATUSREADYMASK;
                
                }
                else
                {
                    break;
                }

                cnt++;
                if(cnt > 1000)
                    break;

            }while(cardReady == 0);

            if(cardReady)
                flagIO = 1;        
        }

        flagMP = response[0] & SDIO_CARD_MEMPRESENTMASK;

//        s18a = response[0] & SDIO_CARD_OCR_S18R;
        
        if(flagMP == 0)
        {
            CardMainType = SDI0_CARD_SDIO_ONLY; //maybe for io device

            return 0;
        }
    }
    else
    {
        sdio_CleanIntStatus(slotID, status);  
        flagF5 = 0;
    }  */


    response[0] = 0;
    if((flagF5 == 0) || (flagMP == 1))
    {
        cnt = 0;
        do{
            //CMD 55
            cmdInfo.cmd = 55;
            cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
            cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
            cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
            cmdInfo.CRCCheck = SDIO_CRCCHECK_ENABLE;
            cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
            cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
            cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
            cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
            cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
            cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
            cmdInfo.para1 = 0;
            cmdInfo.para2 = 0;
            cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

            sdio_SendCMD(slotID, &cmdInfo);

            if(sdio_WaitCMDExe(slotID, &status))
            {
                sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);
            }
            else
            {
                sdio_CleanIntStatus(slotID, status); 
 
                return 0;
            }   

            //ACMD 41
            cmdInfo.cmd = 41;
            cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
            cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
            cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
            cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
            cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
            cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
            cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
            cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
            cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
            cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
            if(flagF8)
                cmdInfo.para1 = 0x40000000 | SDIO_HOST_SUPPORT_OCR;
            else
                cmdInfo.para1 = 0x00000000 | SDIO_HOST_SUPPORT_OCR;
            cmdInfo.para2 = 0;
            cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

            sdio_SendCMD(slotID, &cmdInfo);

            if(sdio_WaitCMDExe(slotID, &status))
            {
                sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);
            }
            else
            {
                sdio_CleanIntStatus(slotID, status); 
 
                return 0;
            }

            cnt++;
            if(cnt > 2000)
                break;

        }while((response[0] & 0x80000000) == 0);

        if(response[0] & 0x80000000)
            flagMEM = 1;

//        s18a = response[0] & SDIO_CARD_OCR_S18R;
        ccs = response[0] & 0x40000000;
    }

/*    if((flagMEM == 1) || (flagIO == 1))   //io pin don't support 1.8v/3.0v voltage
    {
        if(s18a)
        {
            //CMD 11
            cmdInfo.cmd = 11;
            cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
            cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
            cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
            cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
            cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
            cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
            cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
            cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
            cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
            cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
            cmdInfo.para1 = 0;
            cmdInfo.para2 = 0;
            cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

            sdio_SendCMD(slotID, &cmdInfo);

            if(sdio_WaitCMDExe(slotID, &status))
            {
                sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);
            }
            else
            {
                sdio_CleanIntStatus(slotID, status); 
 
                return 0;
            }
        
        }
    }  */

    if((flagMEM == 1) && (flagF2 == 0))
    {
        //CMD 2
        cmdInfo.cmd = 2;
        cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
        cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
        cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
        cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
        cmdInfo.ResType = SDIO_RESTYPE_138BIT; 
        cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
        cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
        cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
        cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
        cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
        cmdInfo.para1 = 0;
        cmdInfo.para2 = 0;
        cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

        sdio_SendCMD(slotID, &cmdInfo);

        if(sdio_WaitCMDExe(slotID, &status))
        {
            sdio_ReadResponse(slotID, SDIO_READRESPONSE_138BIT, response);

            cardReady = response[0] & SDIO_CARD_STATUSREADYMASK;
                
        }
        else
        {
            sdio_CleanIntStatus(slotID, status); 
 
            return 0;
        }

        flagF2 = 1;
    }

    //CMD 3
    cmdInfo.cmd = 3;
    cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
    cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
    cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
    cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
    cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
    cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
    cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
    cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
    cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
    cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
    cmdInfo.para1 = 1 << 16;
    cmdInfo.para2 = 0;
    cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

    sdio_SendCMD(slotID, &cmdInfo);

    if(sdio_WaitCMDExe(slotID, &status))
    {
        sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);

        CardRCA = response[0] & 0xFFFF0000;   
        CardRCA >>= 16;            
    }
    else
    {
        sdio_CleanIntStatus(slotID, status); 
 
        return 0;
    }

    if(flagMEM)
    {
        if(flagIO == 0)
        {
            if(ccs)
            {
                CardMainType = SDI0_CARD_SD_SDHC_SDXC;
            }
            else
            {
                CardMainType = SDI0_CARD_SD_SDSC;
            }
        }
        else
        {
            if(ccs)
            {
                CardMainType = SDI0_CARD_COMBO_SDHC_SDXC;
            }
            else
            {
                CardMainType = SDI0_CARD_COMBO_SDSC;
            }
        }
    }
    else
        return 0;

    sdio_SlotConfigClock(slotID, 2);  //48MHz / (2 * 2) = 12MHz

    //CMD 9, read CSD
    cmdInfo.cmd = 9;
    cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
    cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
    cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
    cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
    cmdInfo.ResType = SDIO_RESTYPE_138BIT; 
    cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
    cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
    cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
    cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
    cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
    cmdInfo.para1 = CardRCA << 16;
    cmdInfo.para2 = 0;
    cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

    sdio_SendCMD(slotID, &cmdInfo);

    if(sdio_WaitCMDExe(slotID, &status))
    {
        sdio_ReadResponse(slotID, SDIO_READRESPONSE_138BIT, response);

        version =  response[3] & 0xC00000;
        version >>= 22;
        
        if(version == 0)
        {
            cnt = response[2] & 0xF00;
            cnt >>= 8;
            if((cnt < 9) || (cnt > 11))
                return 0;

            CardBlockLen = 1 << cnt;

            if(CardBlockLen != 512)
            {
                if(response[2] & 0x80)
                {
                    CardBlockLen = 512;
                }
                else
                    return 0;
            }
            
        }
        else if((version == 1) || (version == 2))  
        {
            CardBlockLen = 512;
        }
        else
            return 0; 

        slot->SRS01 &= 0xFFFFF000;
        slot->SRS01 |= CardBlockLen;

        CardSpeedClass = response[2] & 0xFFF000;
        CardSpeedClass >>= 12;
    }
    else
    {
        sdio_CleanIntStatus(slotID, status); 
 
        return 0;
    }

    /* change sdclk frequency to 24M Hz.*/
 /*   slot->SRS11 &= 0xFFFFFFFB;
    slot->SRS11 &= 0xFFFF00FF;
    slot->SRS11 |= 0x200;
    slot->SRS11 |= 0x4;      */

/*    if((CardMainType == SDI0_CARD_SD_SDSC) || (CardMainType == SDI0_CARD_COMBO_SDSC))
    {
        CardBlockLen = 512;
        //CMD 16
        cmdInfo.cmd = 16;
        cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
        cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
        cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
        cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
        cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
        cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
        cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
        cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
        cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
        cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
        cmdInfo.para1 = CardBlockLen;
        cmdInfo.para2 = 0;
        cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

        sdio_SendCMD(slotID, &cmdInfo);

        if(sdio_WaitCMDExe(slotID, &status))
        {
            sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);              
        }
        else
        {
            sdio_CleanIntStatus(slotID, status); 
 
            return 0;
        }  
    }  */

    //CMD 13, get card status
    cmdInfo.cmd = 13;
    cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
    cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
    cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
    cmdInfo.CRCCheck = SDIO_CRCCHECK_ENABLE;
    cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
    cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
    cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
    cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
    cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
    cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
    cmdInfo.para1 = CardRCA << 16;
    cmdInfo.para2 = 0;
    cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

    sdio_SendCMD(slotID, &cmdInfo);

    if(sdio_WaitCMDExe(slotID, &status))
    {
        sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);           
    }
    else
    {
        sdio_CleanIntStatus(slotID, status); 
 
        return 0;
    }

    if((response[0] & SDIO_CARDSTATUS_MASK) != SDIO_CARDSTATUS_TRAN)
    {
        //CMD 7, go to transfer mode ?
        cmdInfo.cmd = 7;
        cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
        cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
        cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
        cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
        cmdInfo.ResType = SDIO_RESTYPE_48BIT_BUSY;
        cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
        cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
        cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
        cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
        cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
        cmdInfo.para1 = CardRCA << 16;
        cmdInfo.para2 = 0;
        cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

        sdio_SendCMD(slotID, &cmdInfo);

//        if(sdio_WaitCMDExe(slotID, &status))
        if(sdio_WaitCMDWithBusyExe(slotID, &status))
        {
            sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);           
        }
        else
        {
            sdio_CleanIntStatus(slotID, status); 
 
            return 0;
        } 

        response[0] = 0;
        do{

            //CMD 13, get card status
            cmdInfo.cmd = 13;
            cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
            cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
            cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
            cmdInfo.CRCCheck = SDIO_CRCCHECK_ENABLE;
            cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
            cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
            cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
            cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
            cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
            cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
            cmdInfo.para1 = CardRCA << 16;
            cmdInfo.para2 = 0;
            cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

            sdio_SendCMD(slotID, &cmdInfo);

            if(sdio_WaitCMDExe(slotID, &status))
            {
                sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);           
            }
            else
            {
                sdio_CleanIntStatus(slotID, status); 
 
                return 0;
            }
        }while((response[0] & SDIO_CARDSTATUS_MASK) != SDIO_CARDSTATUS_TRAN); 
    }


    return 1;
}


uint32_t sdio_WaitResponse(uint32_t slotID)
{
    SDIOSRSCFG_TypeDef* slot;  
 
    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100)); 
    return 1;
}

SD_CARD_INIT uint32_t sdio_ReadSingleBlock(uint32_t slotID, uint8_t* pdata, uint32_t sector, uint32_t CardBlockLen, uint32_t CardRCA, uint32_t CardMainType)
{
    SDIOSRSCFG_TypeDef* slot;  
    uint32_t status = 0; 
    uint32_t response[4] = {0};
    uint32_t i = 0;
    uint32_t j = 0;
    uint32_t* ptemp;
    SDIO_CMDInfo cmdInfo;
 
    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100)); 

    if(CardBlockLen == 0)
        return 0;

    ptemp = (uint32_t *)pdata;

/*    //CMD 13, get card status
    cmdInfo.cmd = 13;
    cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
    cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
    cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
    cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
    cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
    cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
    cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
    cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
    cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
    cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
    cmdInfo.para1 = CardRCA << 16;
    cmdInfo.para2 = 0;
    cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

    sdio_SendCMD(slotID, &cmdInfo);

    if(sdio_WaitCMDExe(slotID, &status))
    {
        sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);           
    }
    else
    {
        sdio_CleanIntStatus(slotID, status); 
 
        return 0;
    }

    if((response[0] & SDIO_CARDSTATUS_MASK) != SDIO_CARDSTATUS_TRAN)
    {
        //CMD 7, go to transfer mode ?
        cmdInfo.cmd = 7;
        cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
        cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
        cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
        cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
        cmdInfo.ResType = SDIO_RESTYPE_48BIT_BUSY;
        cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
        cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
        cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
        cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
        cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
        cmdInfo.para1 = CardRCA << 16;
        cmdInfo.para2 = 0;
        cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

        sdio_SendCMD(slotID, &cmdInfo);

        if(sdio_WaitCMDExe(slotID, &status))
        {
            sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);           
        }
        else
        {
            sdio_CleanIntStatus(slotID, status); 
 
            return 0;
        } 

        response[0] = 0;
        do{

            //CMD 13, get card status
            cmdInfo.cmd = 13;
            cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
            cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
            cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
            cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
            cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
            cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
            cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
            cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
            cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
            cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
            cmdInfo.para1 = CardRCA << 16;
            cmdInfo.para2 = 0;
            cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

            sdio_SendCMD(slotID, &cmdInfo);

            if(sdio_WaitCMDExe(slotID, &status))
            {
                sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);           
            }
            else
            {
                sdio_CleanIntStatus(slotID, status); 
 
                return 0;
            }
        }while((response[0] & SDIO_CARDSTATUS_MASK) != SDIO_CARDSTATUS_TRAN); 
    }  */

    slot->SRS01 |= (1 << 16); //set block number.

    //CMD 17
    cmdInfo.cmd = 17;
    cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
    cmdInfo.dataPresent = SDIO_DATAPRESENT_ENABLE; 
    cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
    cmdInfo.CRCCheck = SDIO_CRCCHECK_ENABLE;
    cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
    cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
    cmdInfo.dataDirection = SDIO_DATADIRECTION_READ; 
    cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 

    cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_ENABLE; 
    cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 

    if((CardMainType == SDI0_CARD_SD_SDHC_SDXC) || (CardMainType == SDI0_CARD_COMBO_SDHC_SDXC))
    {
        cmdInfo.para1 = sector;
    }
    else if((CardMainType == SDI0_CARD_SD_SDSC) || (CardMainType == SDI0_CARD_COMBO_SDSC))
    {
        cmdInfo.para1 = sector * CardBlockLen;
    }
    cmdInfo.para2 = 0;
    cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

    sdio_SendCMD(slotID, &cmdInfo);

    if(sdio_WaitCMDExe(slotID, &status))
    {
        sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response); 
                     
    }
    else
    {
        sdio_CleanIntStatus(slotID, status); 
 
        return 0;
    }

    j = 0;

    do{
        status = slot->SRS12;
        j++;

        if(status & SDIO_INTSTATUS_DATATIMEOUT)
        {
            slot->SRS12 = status;
            return 0;
        }

/*        if(status & SDIO_INTSTATUS_TRANSFERCOMPLETE)
            break; */
    }
    while((status & SDIO_INTSTATUS_BUFFERREAD ) == 0);
    slot->SRS12 = SDIO_INTSTATUS_BUFFERREAD;

    for(j = 0; j < (CardBlockLen / 4); j++)
    {
        *ptemp = slot->SRS08;
        ptemp++;
    }

    do{
        status = slot->SRS12;
        j++;
    }
    while((status & SDIO_INTSTATUS_TRANSFERCOMPLETE ) == 0);
    slot->SRS12 = status;   

    return 1;
}

uint32_t sdio_ReadMultiBlock(uint32_t slotID, uint8_t* pdata, uint32_t sector, uint32_t count)
{
    SDIOSRSCFG_TypeDef* slot;  
    uint32_t status = 0; 
    uint32_t response[4] = {0};
    uint32_t numOfBlock = 0;
    uint32_t i = 0;
    uint32_t j = 0;
    uint32_t* ptemp;
    SDIO_CMDInfo cmdInfo;
 
    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100)); 

    if(CardBlockLen == 0)
        return 0;

    ptemp = (uint32_t *)pdata; 

    //CMD 13, get card status
    cmdInfo.cmd = 13;
    cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
    cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
    cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
    cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
    cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
    cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
    cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
    cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
    cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
    cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
    cmdInfo.para1 = CardRCA << 16;
    cmdInfo.para2 = 0;
    cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

    sdio_SendCMD(slotID, &cmdInfo);

    if(sdio_WaitCMDExe(slotID, &status))
    {
        sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);           
    }
    else
    {
        sdio_CleanIntStatus(slotID, status); 
 
        return 0;
    }

    if((response[0] & SDIO_CARDSTATUS_MASK) != SDIO_CARDSTATUS_TRAN)
    {
        //CMD 7, go to transfer mode ?
        cmdInfo.cmd = 7;
        cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
        cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
        cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
        cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
        cmdInfo.ResType = SDIO_RESTYPE_48BIT_BUSY;
        cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
        cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
        cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
        cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
        cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
        cmdInfo.para1 = CardRCA << 16;
        cmdInfo.para2 = 0;
        cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

        sdio_SendCMD(slotID, &cmdInfo);

        if(sdio_WaitCMDExe(slotID, &status))
        {
            sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);           
        }
        else
        {
            sdio_CleanIntStatus(slotID, status); 
 
            return 0;
        } 

        response[0] = 0;
        do{

            //CMD 13, get card status
            cmdInfo.cmd = 13;
            cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
            cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE; 
            cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
            cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
            cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
            cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE; 
            cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE; 
            cmdInfo.autoCMD = SDIO_AUTOCMD_NO; 
            cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE; 
            cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 
            cmdInfo.para1 = CardRCA << 16;
            cmdInfo.para2 = 0;
            cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

            sdio_SendCMD(slotID, &cmdInfo);

            if(sdio_WaitCMDExe(slotID, &status))
            {
                sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);           
            }
            else
            {
                sdio_CleanIntStatus(slotID, status); 
 
                return 0;
            }
        }while((response[0] & SDIO_CARDSTATUS_MASK) != SDIO_CARDSTATUS_TRAN); 
    }
   
    {

        slot->SRS01 &= 0x0000FFFF; 

        slot->SRS01 |= (count << 16); //set block number.

        //CMD 18
        cmdInfo.cmd = 18;
        cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;   
        cmdInfo.dataPresent = SDIO_DATAPRESENT_ENABLE; 
        cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
        cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
        cmdInfo.ResType = SDIO_RESTYPE_48BIT; 
        cmdInfo.multiBlock = SDIO_MULTIBLOCK_MULTI; 
        cmdInfo.dataDirection = SDIO_DATADIRECTION_READ; 
        cmdInfo.autoCMD = SDIO_AUTOCMD_CMD12;

        cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_ENABLE; 
        cmdInfo.DMAEnable = SDIO_DMA_DISABLE; 

        if((CardMainType == SDI0_CARD_SD_SDHC_SDXC) || (CardMainType == SDI0_CARD_COMBO_SDHC_SDXC))
        {
            cmdInfo.para1 = sector;
        }
        else if((CardMainType == SDI0_CARD_SD_SDSC) || (CardMainType == SDI0_CARD_COMBO_SDSC))
        {
            cmdInfo.para1 = sector * CardBlockLen;
        }
        cmdInfo.para2 = 0;
        cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

        sdio_SendCMD(slotID, &cmdInfo);

        if(sdio_WaitCMDExe(slotID, &status))
        {
            sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response); 
            
        }
        else
        {
            sdio_CleanIntStatus(slotID, status); 
 
            return 0;
        }

        j = 0;

        for(i = 0; i < 4; i++)
        {
            do{
                status = slot->SRS12;
                j++;
            }
            while((status & SDIO_INTSTATUS_BUFFERREAD ) == 0);
            slot->SRS12 = SDIO_INTSTATUS_BUFFERREAD;

            for(j = 0; j < (CardBlockLen / 4); j++)
            {
                *ptemp = slot->SRS08;
                ptemp++;
            }
        }

        do{
            status = slot->SRS12;
            i++;
        }
        while((status & SDIO_INTSTATUS_TRANSFERCOMPLETE) == 0);
        sdio_CleanIntStatus(slotID, status); 
 
    } 

    return 1;
}

/*SD_CARD_INIT*/ uint32_t sdio_WriteSingleBlock(uint32_t slotID, uint8_t* pdata, uint32_t sector, uint32_t CardBlockLen, uint32_t CardRCA, uint32_t CardMainType)
{
    SDIOSRSCFG_TypeDef* slot;
    uint32_t status = 0;
    uint32_t response[4] = {0};
    uint32_t i = 0;
    uint32_t j = 0;
    uint32_t* ptemp;
    SDIO_CMDInfo cmdInfo;

    slot = (SDIOSRSCFG_TypeDef*)(SDIO_SRS0_BASE + (slotID * 0x100));

    if(CardBlockLen == 0)
        return 0;

    ptemp = (uint32_t *)pdata;

/*    //CMD 13, get card status
    cmdInfo.cmd = 13;
    cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;
    cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE;
    cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
    cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
    cmdInfo.ResType = SDIO_RESTYPE_48BIT;
    cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE;
    cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE;
    cmdInfo.autoCMD = SDIO_AUTOCMD_NO;
    cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE;
    cmdInfo.DMAEnable = SDIO_DMA_DISABLE;
    cmdInfo.para1 = CardRCA << 16;
    cmdInfo.para2 = 0;
    cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

    sdio_SendCMD(slotID, &cmdInfo);

    if(sdio_WaitCMDExe(slotID, &status))
    {
        sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);
    }
    else
    {
        sdio_CleanIntStatus(slotID, status);

        return 0;
    }

    if((response[0] & SDIO_CARDSTATUS_MASK) != SDIO_CARDSTATUS_TRAN)
    {
        //CMD 7, go to transfer mode ?
        cmdInfo.cmd = 7;
        cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;
        cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE;
        cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
        cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
        cmdInfo.ResType = SDIO_RESTYPE_48BIT_BUSY;
        cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE;
        cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE;
        cmdInfo.autoCMD = SDIO_AUTOCMD_NO;
        cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE;
        cmdInfo.DMAEnable = SDIO_DMA_DISABLE;
        cmdInfo.para1 = CardRCA << 16;
        cmdInfo.para2 = 0;
        cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

        sdio_SendCMD(slotID, &cmdInfo);

        if(sdio_WaitCMDExe(slotID, &status))
        {
            sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);
        }
        else
        {
            sdio_CleanIntStatus(slotID, status);

            return 0;
        }

        response[0] = 0;
        do{

            //CMD 13, get card status
            cmdInfo.cmd = 13;
            cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;
            cmdInfo.dataPresent = SDIO_DATAPRESENT_DISABLE;
            cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
            cmdInfo.CRCCheck = SDIO_CRCCHECK_DISABLE;
            cmdInfo.ResType = SDIO_RESTYPE_48BIT;
            cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE;
            cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE;
            cmdInfo.autoCMD = SDIO_AUTOCMD_NO;
            cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_DISABLE;
            cmdInfo.DMAEnable = SDIO_DMA_DISABLE;
            cmdInfo.para1 = CardRCA << 16;
            cmdInfo.para2 = 0;
            cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

            sdio_SendCMD(slotID, &cmdInfo);

            if(sdio_WaitCMDExe(slotID, &status))
            {
                sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);
            }
            else
            {
                sdio_CleanIntStatus(slotID, status);

                return 0;
            }
        }while((response[0] & SDIO_CARDSTATUS_MASK) != SDIO_CARDSTATUS_TRAN);
    }  */

    slot->SRS01 |= (1 << 16); //set block number.

    //CMD 24
    cmdInfo.cmd = 24;
    cmdInfo.cmdType = SDIO_CMDTYPE_NORMAL;
    cmdInfo.dataPresent = SDIO_DATAPRESENT_ENABLE;
    cmdInfo.indexCheck = SDIO_INDEXCHECK_DISABLE;
    cmdInfo.CRCCheck = SDIO_CRCCHECK_ENABLE;
    cmdInfo.ResType = SDIO_RESTYPE_48BIT;
    cmdInfo.multiBlock = SDIO_MULTIBLOCK_SINGLE;
    cmdInfo.dataDirection = SDIO_DATADIRECTION_WRITE;
    cmdInfo.autoCMD = SDIO_AUTOCMD_NO;

    cmdInfo.blockCountEnable = SDIO_BLOCKCOUNT_ENABLE;
    cmdInfo.DMAEnable = SDIO_DMA_DISABLE;

    if((CardMainType == SDI0_CARD_SD_SDHC_SDXC) || (CardMainType == SDI0_CARD_COMBO_SDHC_SDXC))
    {
        cmdInfo.para1 = sector;
    }
    else if((CardMainType == SDI0_CARD_SD_SDSC) || (CardMainType == SDI0_CARD_COMBO_SDSC))
    {
        cmdInfo.para1 = sector * CardBlockLen;
    }
    cmdInfo.para2 = 0;
    cmdInfo.usePara2 = SDIO_USEPARA2_DISABLE;

    sdio_SendCMD(slotID, &cmdInfo);

    if(sdio_WaitCMDExe(slotID, &status))
    {
        sdio_ReadResponse(slotID, SDIO_READRESPONSE_48BIT, response);

    }
    else
    {
        sdio_CleanIntStatus(slotID, status);

        return 0;
    }

    j = 0;

    do{
        status = slot->SRS12;
        j++;

        if(status & SDIO_INTSTATUS_DATATIMEOUT)
        {
            slot->SRS12 = status;
            return 0;
        }

/*        if(status & SDIO_INTSTATUS_TRANSFERCOMPLETE)
            break; */
    }
    while((status & SDIO_INTSTATUS_BUFFERWRITE ) == 0);
    slot->SRS12 = SDIO_INTSTATUS_BUFFERWRITE;

    for(j = 0; j < (CardBlockLen / 4); j++)
    {
        slot->SRS08 = *ptemp;
        ptemp++;
    }

    do{
        status = slot->SRS12;
        j++;
    }
    while((status & SDIO_INTSTATUS_TRANSFERCOMPLETE ) == 0);
    slot->SRS12 = status;

    return 1;
}

/*uint32_t sdio_ReadData(uint32_t slotID, uint8_t* pdata)
{
    uint32_t numOfBlock = 0;
    uint32_t i = 0;

    for(i = 0; i < 4; i++)
    {
        if(sdio_ReadSingleBlock(slotID, pdata, i) == 0)
          return 0;

        pdata += 512;
    }
    return 1;
} */

SD_CARD_INIT void sdio_LoadStage2Code(void)
{
    uint32_t j = 0;
    uint32_t i = 0;
    uint32_t cnt;
    uint32_t sizeOfFile;
    uint32_t csize;
    uint32_t CardBlockLen;
    uint32_t clstNum;
    uint32_t database;
    uint32_t clstSize;
    uint32_t clst;
    uint32_t sector;
    uint32_t CardRCA;
    uint32_t CardMainType;
    uint32_t *pclst;
    uint8_t  *pdata;


    sizeOfFile = *(uint32_t *) 0x103800;
    csize = *(uint32_t *) 0x103804;
    CardBlockLen = *(uint32_t *) 0x103808;
    clstNum = *(uint32_t *) 0x10380C;
    database = *(uint32_t *) 0x103810;
    CardRCA = *(uint32_t *) 0x103814;
    CardMainType = *(uint32_t *) 0x103818;

    if(CardBlockLen == 0)
        return;

    clstSize = csize * CardBlockLen;

    if(clstNum != (sizeOfFile + clstSize - 1) / clstSize)
        return;

    if(clstNum > 504)
        return;

    pclst = (uint32_t *) 0x103820;
    pdata = (uint8_t *) 0x80800;
    cnt = 0;

    for(i = 0; i < clstNum; i++)
    {
//        clst = *pclst;

        sector = database + (*pclst) * csize;

        for(j = 0; j < csize; j++)
        {
            if(cnt >= 2048)
            {
                if(sdio_ReadSingleBlock(SDIO_SLOT0, pdata, sector + j, CardBlockLen, CardRCA, CardMainType) == 0)
                  return;

                pdata += CardBlockLen;
            }

            cnt += CardBlockLen;

            if((cnt >= sizeOfFile) || (cnt >= 18432))
                return;

        }

        pclst++;

    }

    return;
}

#ifdef CPU0_CODE_IN_SD_CARD
__INIT_STAGE2
#endif
void sdio_LoadMainCode(void)
{
    uint32_t j = 0;
    uint32_t i = 0;
    uint32_t cnt;
    uint32_t sizeOfFile;
    uint32_t csize;
    uint32_t CardBlockLen;
    uint32_t clstNum;
    uint32_t database;
    uint32_t clstSize;
    uint32_t clst;
    uint32_t sector;
    uint32_t CardRCA;
    uint32_t CardMainType;
    uint32_t *pclst;
    uint8_t  *pdata;


    sizeOfFile = *(uint32_t *) 0x103800;
    csize = *(uint32_t *) 0x103804;
    CardBlockLen = *(uint32_t *) 0x103808;
    clstNum = *(uint32_t *) 0x10380C;
    database = *(uint32_t *) 0x103810;
    CardRCA = *(uint32_t *) 0x103814;
    CardMainType = *(uint32_t *) 0x103818;

    if(CardBlockLen == 0)
        return;

    clstSize = csize * CardBlockLen;

    if(clstNum != (sizeOfFile + clstSize - 1) / clstSize)
        return;

    if(clstNum > 504)
        return;

    pclst = (uint32_t *) 0x103820;
    pdata = (uint8_t *) 0x20200000;
    cnt = 0;

    for(i = 0; i < clstNum; i++)
    {
//        clst = *pclst;

        sector = database + (*pclst) * csize;

        for(j = 0; j < csize; j++)
        {
            if(cnt >= 18432)
            {
                if(sdio_ReadSingleBlock(SDIO_SLOT0, pdata, sector + j, CardBlockLen, CardRCA, CardMainType) == 0)
                  return;

                pdata += CardBlockLen;
            }

            cnt += CardBlockLen;

            if(cnt >= sizeOfFile)
                break;

        }

        pclst++;

    }

    return;
}

