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
#include "ahmifsFlash.h"

#ifdef __cplusplus
extern "C" {
#endif

void ahmifs_flash_setWriteProtect(void)
{
    csi_hal_extern_flash_SetWriteProtect();
}

void ahmifs_flash_clrWriteProtect(void)
{
    csi_hal_extern_flash_ClearWriteProtect();
}

void ahmifs_flash_erase(unsigned long addr)
{
    csi_hal_extern_flash_block_erase(addr);
}

void ahmifs_flash_write(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    csi_hal_extern_flash_write(addr, size, buffer);
}

uint32_t ahmifs_flash_read(unsigned long addr, unsigned long size, unsigned char *buffer)
{
    return csi_hal_extern_flash_read(addr, size, buffer);
}

#ifdef __cplusplus
}
#endif


