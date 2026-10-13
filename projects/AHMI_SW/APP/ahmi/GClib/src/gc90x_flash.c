/**
  ******************************************************************************
  * @file    gc90x_flash.c
  * @author  GraphichinaSX Team
  * @version V1.0.0
  * @date    23-April-2019
  * @brief   This file provides all the FLASH firmware functions.
  ******************************************************************************
	*/
	
/* Includes ------------------------------------------------------------------*/
#include "gc90x_flash.h"
//#include "texture_flash.h"
//#include "ROMData.h"
//
//extern const unsigned int constROMData_ProgramData[];
//extern const unsigned int constROMData_InitFlash[];
//extern const unsigned int constROMData_CMDRead[];
//extern const unsigned int constROMData_CMDWrite[];
//extern const unsigned int constROMData_EraseSector[];
//extern const unsigned int constROMData_EraseBlock[];
//extern const unsigned int constROMData_ReadData[];
//extern const unsigned int constROMData_SetWriteProtect[];
//extern const unsigned int constROMData_ClrWriteProtect[];

/**
  * @brief  Protect whole internal Flash from WRITE and ERASE command for GD flash
  * @note   This function can be used for all gc90x devices.
  * @param  Page_Address: The page start address to be erased.
  */
void INTERNAL_FLASH_SetWriteProtect(void)
{
//    ext_flash_setWriteProtect();
}

/**
  * @brief  Unprotect whole internal Flash from WRITE and ERASE command for GD flash
  * @note   This function can be used for all gc90x devices.
  * @param  Page_Address: The page start address to be erased.
  */
void INTERNAL_FLASH_ClrWriteProtect(void)
{
//    ext_flash_clrWriteProtect();
}    

/**
  * @brief  Erases a specified Sector INTERNAL FLASH page.
  * @note   This function can be used for all gc90x devices.
  * @param  Page_Address: The page start address to be erased.
  */
void INTERNAL_FLASH_SectorErasePage(uint32_t Page_Address)
{
//    ext_flash_erase(Page_Address);
}

/**
  * @brief  Programs buffer data at a specified address.
  * @note   This function can be used for all gc90x devices.
  * @param  Address: specifies the address to be writed.
  * @param  DataSize: specifies the data size to be writed.
  * @param  *buffer: specifies the data to be writed.
    * @retval FLASH Status: The returned value can be:
    *                   FLASHSTATUS_ERROR or FLASHSTATUS_OK.
  */
uint32_t INTERNAL_FLASH_WriteData(uint32_t Address, uint32_t DataSize, uint8_t *buffer)
{
//    ext_flash_write(Address, DataSize, buffer);
    return FLASHSTATUS_OK;
}

/**
  * @brief  Read a specified address in data buffer.
  * @note   This function can be used for all gc90x devices.
  * @param  Address: specifies the address to be read.
  * @param  DataSize: specifies the data size to be read.
  * @param  *buffer: specifies the data to be read.
  * @retval FLASH Status: The returned value can be: 
    *                   FLASHSTATUS_ERROR or FLASHSTATUS_OK.
  */
uint32_t INTERNAL_FLASH_ReadData(uint32_t Address, uint32_t DataSize, uint8_t *buffer)
{
//    ext_flash_read(Address, DataSize, buffer);
    return FLASHSTATUS_OK;
}
