////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer:     
//
// Create Date:   2015/11/17
// File Name:     Trace.h
// Project Name:  AHMISimulator
// 
// Revision:
// Revision 2.00 - File Created 2015/11/17 by...
// Additional Comments:
//    
// 
////////////////////////////////////////////////////////////////////////////////

#ifndef AHMIFSFLASH__H
#define AHMIFSFLASH__H

#include "ahmifsType.h"
#include "csi_hal_driver_flash.h"

#ifdef __cplusplus
extern "C" {
#endif

void ahmifs_flash_setWriteProtect(void);
void ahmifs_flash_clrWriteProtect(void);
void ahmifs_flash_erase(unsigned long addr);
//uint32_t ahmifs_flash_sector_erase(unsigned long addr);
void ahmifs_flash_write(unsigned long addr, unsigned long size, unsigned char *buffer);
uint32_t ahmifs_flash_read(unsigned long addr, unsigned long size, unsigned char *buffer);


#ifdef __cplusplus
}
#endif


#endif


