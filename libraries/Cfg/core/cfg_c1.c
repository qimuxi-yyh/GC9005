#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "cfg_c1.h"

__attribute__ ((aligned(4))) static CFG_tstUpgCfg g_CFG_UpgCfg;


#ifndef CONFIG_RUN_BOOTLOADER
/**
  * @name       CFG_vInit_ByDynamicAddr
  * @brief      CFG module initialization function
  * @note       If intialization failed, will blocked
  * @param      pAddr: specify the address to get CFG configuration, be careful maybe this address is temporary
  * @retval     none
  * @author     
  * @date       2024-01-22
  */
void CFG_vInit_ByDynamicAddr(uint8_t* pAddr)
{
    if(CFG_bCheckVaild((CFG_tstUpgCfg *)pAddr))
    {
        memcpy(&g_CFG_UpgCfg, pAddr, sizeof(CFG_tstUpgCfg));
        CFG_SetCfgPtr(&g_CFG_UpgCfg);
    }
    else if((CFG_bCheckVaild(CFG_GetCfgPtrOnRom())))
    {
        CFG_SetCfgPtr(CFG_GetCfgPtrOnRom());
    }
    else
    {
        /* Assert Fatal error */
        while(1);
    }
}
#endif


/**
  * @name       CFG_vInit
  * @brief      CFG module initialization function
  * @note       If intialization failed, will blocked
  * @param      none  
  * @retval     none
  * @author     
  * @date       2023-07-05
  */
void CFG_vInit(void)
{
    if(CFG_bCheckVaild(CFG_START_ADDR))
    {
        memcpy(&g_CFG_UpgCfg, CFG_START_ADDR, sizeof(CFG_tstUpgCfg));
        CFG_SetCfgPtr(&g_CFG_UpgCfg);
    }
    else if((CFG_bCheckVaild(CFG_GetCfgPtrOnRom())))
    {
        CFG_SetCfgPtr(CFG_GetCfgPtrOnRom());
    }
    else
    {
        /* Assert Fatal error */
        while(1);
    }
}


/**
  * @name       CFG_bCheckVaild
  * @brief      CFG module initialization function
  * @note       
  * @param      flag:  
  * @retval     bool:
  * @author     
  * @date       2023-07-05
  */
bool CFG_bCheckVaild(CFG_tstUpgCfg * cfg)
{
    uint32_t size, i;
    uint8_t * ptr;
    uint16_t checkSum = 0;
    
    if((cfg->Head.valid_flag == CFG_MAGIC_NUM) && (cfg->Head.version == CFG_VERSION))
    {
        size = cfg->Head.size;
        ptr = (uint8_t *)((uint32_t)cfg + sizeof(cfg->Head));
        for(i = 0; i < size; i++)
        {
            checkSum += *ptr++;
        }
        
        if((checkSum & 0xFFFF) == cfg->Head.checksum)
        {
            return TRUE;
        }
    }
    else
    {
        /* do nothing */
    }
    
    return FALSE;
}

