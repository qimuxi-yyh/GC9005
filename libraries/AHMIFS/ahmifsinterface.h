/*
 * ahmifs.cpp
 *
 *  Created on: 2022年3月21日
 *      Author: zeyuc
 */

#ifndef AHMIFSINTERFACE_H
#define AHMIFSINTERFACE_H

#ifdef __cplusplus
extern "C" {
#endif


int openFile(char* name, u8 compress, u32 size, uint32_t* pLogicaddr, uint32_t* pPhysicalAddr);
uint32_t getFileLogicAddr(void);
void setFileOffset(uint32_t offset);
int32_t AHMIFSFileWrite(u32 size, u32 *retLen, u8* buffer);
int32_t AHMIFSFileRead(u32 size, u32 *retLen, u8* buffer);

#ifdef __cplusplus
}
#endif

#endif
