////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer:     AHMI 
//
// Create Date:   2021/07/05
// File Name:     upgrade_sm.c
// Project Name:  CPU0_Bootloader_Redesign
// 
// Revision:
// Revision 1.0.0 - File Created 2021/06/22 by Zhu Jiahai
////////////////////////////////////////////////////////////////////////////////

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "upgrade_c1.h"
#include "FreeRTOS.h"
#include "task.h"
#include "gc9005.h"
#include "gc9005_sdk_hal.h"
#include "DrawProgramBar.h"
#include "DiagPlatform.h"
#include "gc9005_sdio.h"
#include "gc90x_ahmi.h"
#include "gc90x_display.h"
#include "gc90x_cache.h"
#include "gc9005_encrypt.h"
#include "mipi_chip_driver.h"

UPG_tstWorkBuf UPG_stWorkBuf;
UPG_tstWorkBuf *UPG_pstWorkBuf = &UPG_stWorkBuf;
FATFS fatFs;
FIL myFil;
DIR myDir;

extern uint32_t TextureFlashSize;
extern void HAL_DMA_Reset(DMA_TypeDef *DMAx);
extern const char BootVersion[32];

UPG_tstPrebuildConfig UPG_astPrebuildConfig[] =
{
    /* Can configure it in ci.h */
    UPG_PRECONFIG
};


/**
  * @name       UPG_SM__Jump_User_Application
  * @brief      Jump to application function, if jump to application function,will not return
  * @note       
  * @param      void
  * @retval     void
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
__ILM_CODE_2 void UPG_SM__JumpToCPU0APP(void)
{
    char* cpu0_version = (char*)(APP_CPU0_RAM_ADDR + CPU0_VERSION_OFFSET);

    if((cpu0_version[0] == '1') && (cpu0_version[1] == '.') && (cpu0_version[2] == '1') && (cpu0_version[3] == '0'))
    {
        uint32_t JumpAddress;           //start address of application function.
        pFunction Jump_To_Application;  //function pointer for application function.

        /* Before jump, reset selfUpgrade operation flag,  prevent from influencing next upgrade */
        UPG_BTLD_vResetSelfUpgOp();

        JumpAddress = (APP_CPU0_RUN_ADDR);

        /* Set application function pointer. */
        Jump_To_Application = (pFunction)JumpAddress;

        /* Jump to appliocation function. */
        Jump_To_Application();

        return ;
    }

    UART_SendData(SOC_DEBUG_UART, '\r');
    UART_SendData(SOC_DEBUG_UART, '\n');
    UART_SendData(SOC_DEBUG_UART, 'c');
    UART_SendData(SOC_DEBUG_UART, 'p');
    UART_SendData(SOC_DEBUG_UART, 'u');
    UART_SendData(SOC_DEBUG_UART, '0');
    UART_SendData(SOC_DEBUG_UART, 'a');
    UART_SendData(SOC_DEBUG_UART, 'p');
    UART_SendData(SOC_DEBUG_UART, 'p');
    UART_SendData(SOC_DEBUG_UART, ' ');
    UART_SendData(SOC_DEBUG_UART, 'e');
    UART_SendData(SOC_DEBUG_UART, 'r');
    UART_SendData(SOC_DEBUG_UART, 'r');
    UART_SendData(SOC_DEBUG_UART, '\r');
    UART_SendData(SOC_DEBUG_UART, '\n');
    while(1);
}



/**
  * @name       UPG_SM__vInit
  * @brief      Initialization function, initialize variable
  * @note       
  * @param      void
  * @retval     void
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
void UPG_SM__vInit(void)
{
    memset(UPG_pstWorkBuf, 0, sizeof(UPG_tstWorkBuf));
    /* load FATFS, FIL */
    UPG_pstWorkBuf->pFatFs = &fatFs;
    UPG_pstWorkBuf->pFil = &myFil;
    UPG_pstWorkBuf->pDir = &myDir;

#if defined(USE_AB_DRIVER)
    for(int i=0; i<UPG_enUpgFileCount; i++)
    {
        if(UPG_astPrebuildConfig[i].enUpgFileType == UPG_enUpgFileCpu0Bin)
        {
            UPG_astPrebuildConfig[i].pu8UpgFlashStartAdress = (uint8_t*)(getCpu0BakupStartAddr());
        }

        if(UPG_astPrebuildConfig[i].enUpgFileType == UPG_enUpgFileCpu1Bin)
        {
            UPG_astPrebuildConfig[i].pu8UpgFlashStartAdress = (uint8_t*)(getCpu1BakupStartAddr());
        }

        if(UPG_astPrebuildConfig[i].enUpgFileType == UPG_enUpgFileTexture)
        {
            UPG_astPrebuildConfig[i].pu8UpgFlashStartAdress = (uint8_t*)(getTexBakupStartAddr());
        }
    }
#endif

    UPG_pstWorkBuf->pstPbConfig = UPG_astPrebuildConfig;
    UPG_pstWorkBuf->u8FileCount = sizeof(UPG_astPrebuildConfig) / sizeof(UPG_tstPrebuildConfig);

    /* Calculate bootloader self-upg Flash address dynamically */
    #if 0
    if(TextureFlashSize > BOOTLOADER_SAVE_OFFSET)
    {
        UPG_pstWorkBuf->u32BootloaderAdaptedFlashAddr = BOOTLOADER_START_ADDR + TextureFlashSize - BOOTLOADER_SAVE_OFFSET;
    }
    else
    {
        UPG_pstWorkBuf->u32BootloaderAdaptedFlashAddr = TEXTURE_FLASH_MAX_ADDR - BOOTLOADER_SAVE_OFFSET;
    }
    #else
    /* GC 9005 use fixed address to save bootloader.bin */
    UPG_pstWorkBuf->u32BootloaderAdaptedFlashAddr = BOOTLOADER_SAVE_ADDR;
    #endif
	
	/* get from configfile */
    if(CFG_Get_cfg_can())
    {
        UPG_pstWorkBuf->bExistUpgComCAN = TRUE_1;
    }
    else
    {
        UPG_pstWorkBuf->bExistUpgComCAN = FALSE_0;
    }

    if(CFG_Get_cfg_uart())
    {
        UPG_pstWorkBuf->bExistUpgComUART = TRUE_1;
    }
    else
    {
        UPG_pstWorkBuf->bExistUpgComUART = FALSE_0;
    }

    if(CFG_Get_cfg_sd())
    {
        UPG_pstWorkBuf->bExistUpgComSD = TRUE_1;
    }
    else
    {
        UPG_pstWorkBuf->bExistUpgComSD = FALSE_0;
    }

    if(CFG_Get_cfg_usb())
    {
        UPG_pstWorkBuf->bExistUpgComUSB = TRUE_1;
    }
    else
    {
        UPG_pstWorkBuf->bExistUpgComUSB = FALSE_0;
    }
    
}


/**
  * @name       UPG_SM__vUpgrade
  * @brief      state machine upgrade function
  * @note       
  * @param      pstWorkBuf: pointer to the main work buffer
  * @retval     void
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
void UPG_SM__vUpgrade(UPG_tstWorkBuf *pstWorkBuf)
{
    switch (pstWorkBuf->enSubSM)
    {
		case UPG_enSubSM_Process_Passive:
		    UPG_SUBSM_PAS__vProcess(pstWorkBuf);
		    break;
			
        case UPG_enSubSM_Process_Active:
            UPG_SUBSM__vProcess(pstWorkBuf);
            break;
        
        case UPG_enSubSM_GetComMode:
            UPG_SUBSM__vGetComMode(pstWorkBuf);
            break;
        default:
            // Log error: to do
            break;
    }
}

/**
  * @name       UPG_SM__vSystemDeinit
  * @brief      System Deinit before jumping to Application function
  * @note       
  * @param      none
  * @retval     void
  * @author     Yn
  * @date       2022-12-19
  */
void UPG_SM__vSystemDeinit(void)
{
//    ShareMemory_InterruptDISABLE();
	
//    SysTimer_Stop();
//    ECLIC_DisableIRQ(SYSTIMER_IRQn);

//    if((GetDisplayOutputMode() == DISPALY_OUTMODE_MIPI) && CFG_Get_mipi_screen_if_need_conf())
//    {
//        MIPIChip_DriverICDeinit();
//    }

    sdio_HostDeinit();

	ECLIC_DisableIRQ(USB_IRQn); //add 9005
	ECLIC_DisableIRQ(MUSBHFSC_IRQn);

	Reset_AHMI();
//	DISPLAY_Cmd(DISABLE);
//	HAL_RCC_ResetDISP();
	DramCache_Reset();

	HAL_DMA_Reset(DMA);
    #if SHAREDRAM_SIZE < 16
    #error "SHAREDRAM_SIZE must be at least 16 bytes"
    #endif
   //clear all shared memory ram data，but not trigger interrupt
    for(uint32_t i=0U; i<((SHAREDRAM_SIZE-16)/4); i++)
    {
        *((volatile uint32_t *)SHAREDRAM_BASE + i) = 0;
    }

    vTaskEndScheduler();
    /* Disable all interrupt */
    __disable_irq();

}

__ILM_CODE_2 void UPG_SM__JumpToCPU1APP(void)
{
    char* cpu1_version = (char*)(APP_CPU1_RAM_ADDR + CPU1_VERSION_OFFSET);

    if((cpu1_version[0] == '1') && (cpu1_version[1] == '.') && (cpu1_version[2] == '1') && (cpu1_version[3] == '0'))
    {
        //clear bootloader code and ram space
        for(int i=0; i<1024*1024/4; i++)
        {
            *(volatile uint32_t *)((uint32_t)(&BootVersion) - 0x200 + i*4) = 0;
        }

        /* Start cpu1 App. */
        uint32_t cpu1DataStartAddr = DRAM_CACHE->BaseAddr - 0x200;
        *(uint32_t *)(cpu1DataStartAddr+4) = APP_CPU1_RAM_ADDR;
        *(uint32_t *)(cpu1DataStartAddr) = 0xA5A55A5A;
        //DCache_Flush();
        __RV_CSR_WRITE(CCM_UCOMMAND, DCACHE_WB_ALL);

        return ;
    }

    UART_SendData(SOC_DEBUG_UART, '\r');
    UART_SendData(SOC_DEBUG_UART, '\n');
    UART_SendData(SOC_DEBUG_UART, 'c');
    UART_SendData(SOC_DEBUG_UART, 'p');
    UART_SendData(SOC_DEBUG_UART, 'u');
    UART_SendData(SOC_DEBUG_UART, '1');
    UART_SendData(SOC_DEBUG_UART, 'a');
    UART_SendData(SOC_DEBUG_UART, 'p');
    UART_SendData(SOC_DEBUG_UART, 'p');
    UART_SendData(SOC_DEBUG_UART, ' ');
    UART_SendData(SOC_DEBUG_UART, 'e');
    UART_SendData(SOC_DEBUG_UART, 'r');
    UART_SendData(SOC_DEBUG_UART, 'r');
    UART_SendData(SOC_DEBUG_UART, '\r');
    UART_SendData(SOC_DEBUG_UART, '\n');
}

__ILM_CODE_2 void UPG_SM__Jump(void)
{
    __asm__ volatile (
        "mv sp, %0"
        :
        : "r" (0x00108000)
    );

    PMU->RST_STATUS.value = 0;  //clear reset status

    UPG_SM__JumpToCPU1APP();

    UPG_SM__JumpToCPU0APP();
}

/**
  * @name       UPG_SM__vUpgrade
  * @brief      state machine jumping to Application function
  * @note       
  * @param      pstWorkBuf: pointer to the main work buffer
  * @retval     void
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
void UPG_SM__vJumpToApp(UPG_tstWorkBuf *pstWorkBuf)
{
    uint32_t counter = 0;
    UPG_LOG("vJumpToApp\r\n");

#ifdef USE_SXW_ENCRYPT
    char* pAddress;
#endif

    if(APP_CPU0_FLASH_ADDR == CPU0_START_ADDRESS_A)
    {
        UPG_LOG("cpu0A\r\n");
    }
    else if(APP_CPU0_FLASH_ADDR == CPU0_START_ADDRESS_B)
    {
        UPG_LOG("cpu0B\r\n");
    }
    else
    {
        UPG_LOG("cpu0ELSE\r\n");
    }

    if(APP_CPU1_FLASH_ADDR == CPU1_START_ADDRESS_A)
    {
        UPG_LOG("cpu1A\r\n");
    }
    else if(APP_CPU1_FLASH_ADDR == CPU1_START_ADDRESS_B)
    {
        UPG_LOG("cpu1B\r\n");
    }
    else
    {
        UPG_LOG("cpu1ELSE\r\n");
    }
    /* close Timer Service (include Timer0 interrupt) */
    SRV_TIMER_vDeInit();
    
    DRAW_vDeinit();
    
    /* Before jumping, deinit device */
    if(pstWorkBuf->bExistUpgComCAN)
    {
        CANDIAG_vCanFdHwDeInit();
    }
    if(pstWorkBuf->bExistUpgComUART)
    {
        UPG_UART_vUartHwDeInit();
    }

	/* System Deinit.*/
	UPG_SM__vSystemDeinit();

    /*Before Jump to APP, check if need to upgrade bootloader from Flash to Flash */
    if(UPG_BTLD_vGetIfNeedUpgBootloader())
    {
        if(UPG_BTLD_bIfBootloaderValid((uint8_t *)pstWorkBuf->u32BootloaderAdaptedFlashAddr))
        {
            UPG_BTLD_vUpgBootloader((uint8_t *)pstWorkBuf->u32BootloaderAdaptedFlashAddr);
        }
        else
        {
            /* Log err */
        }
    }

    UPG_LOG("copy\r\n");

#ifdef USE_SXW_ENCRYPT
    pAddress = (char*)CPU1_VERSION_ADDRESS;
    if ('1'==pAddress[0] && '.'==pAddress[1])
    {
#endif

        /* GC9005 need to copy code to specified address */
        UPG_vCopyCode2Ram((void*)APP_CPU0_RAM_ADDR, (void*)APP_CPU0_FLASH_ADDR, APP_CPU0_SIZE);

        UPG_vCopyCode2Ram((void*)APP_CPU1_RAM_ADDR, (void*)APP_CPU1_FLASH_ADDR, APP_CPU1_SIZE);

        DRAM_CACHE->DramCacheFlush = 1;

#ifdef USE_SXW_ENCRYPT
    }
    else
    {
        DRAM_CACHE->DramCacheFlush = 1;

        Encrypt_EnableDeEncrypt(0x42000000, get_flash_uid());

        DCache_Flush();

        /* GC9005 need to copy code to specified address */
        for(counter = 0; counter < APP_CPU0_SIZE;)
        {
            csi_hal_internal_flash_read(APP_CPU0_FLASH_ADDR + counter, QSPI_NAND_BUFFER_LEN, (unsigned char *)(APP_CPU0_RAM_ADDR + counter));
            counter += QSPI_NAND_BUFFER_LEN;
        }

        for(counter = 0; counter < APP_CPU1_SIZE;)
        {
            csi_hal_internal_flash_read(APP_CPU1_FLASH_ADDR + counter, QSPI_NAND_BUFFER_LEN, (unsigned char *)(APP_CPU1_RAM_ADDR + counter));
            counter += QSPI_NAND_BUFFER_LEN;
        }

        DRAM_CACHE->DramCacheFlush = 1;
        Encrypt_DisableDeEncrypt();
    }
#endif

    UPG_LOG("jump");

    DCache_Flush();

    HAL_RCC_ResetWDG();

    UPG_SM__Jump();
}



/**
  * @name       UPG_SM__vErrorDeal
  * @brief      state machine errer deal function
  * @note       
  * @param      pstWorkBuf: pointer to the main work buffer
  * @retval     void
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
void UPG_SM__vErrorDeal(UPG_tstWorkBuf *pstWorkBuf)
{
    /* Print error information to File */
    if((NULL != pstWorkBuf) && (NULL != pstWorkBuf->pFil))
    {
        f_close(pstWorkBuf->pFil);
        pstWorkBuf->pFil = NULL;
    }

//    if((NULL != pstWorkBuf->pFil) && (pstWorkBuf->bFlagFfOperation))
    {
        EM_vPrintErrorInfoToFile();
    }
    
    UPG_pstWorkBuf->enMainSM = UPG_enMainSM_Invalid;

//    /* Reset system */
//    NVIC_SystemReset();
}



/**
  * @name       UPG_SM__vMainSmProcess
  * @brief      main state machine deal function
  * @note       
  * @param      pstWorkBuf: pointer to the main work buffer
  * @retval     void
  * @author     Zhu Jiahai
  * @date       2021-06-22
  */
void UPG_SM__vMainSmProcess(void)
{
    switch (UPG_pstWorkBuf->enMainSM)
    {
        case UPG_enMainSM_Upgrade:
            UPG_SM__vUpgrade(UPG_pstWorkBuf);            
            break;
        
        case UPG_enMainSM_Init:
            /* Can do some initialization */       
            UPG_pstWorkBuf->enMainSM = UPG_enMainSM_Upgrade;
            break;

        case UPG_enMainSM_JumpToApp:
            UPG_SM__vJumpToApp(UPG_pstWorkBuf);

            break;
        
        case UPG_enMainSM_Error:
            UPG_SM__vErrorDeal(UPG_pstWorkBuf);
            break;

        default:
            // Log error: to do
            break;
    }
}



