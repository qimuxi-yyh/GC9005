#include "gzipBlock.h"

#include "csi_spiflash.h"

#include "zlib.h"

#ifdef __cplusplus
extern "C"{
#endif
	#include "csi_hal_driver_flash.h"
#ifdef __cplusplus
};
#endif

#ifndef CHIP_GC9002_NoHyper
extern void decompress_first256bytes(uint8_t* compressedData, uint8_t* outputBuffer);
// 模拟NAND存储数组
 GzipBlockInfoSt nand[MAX_BLOCKS];
 GzipBlockInfoSt InterGzip[MAX_BLOCKS];
// 内存中的块状态表（加速查询）
//BlockState block_table[MAX_BLOCKS];

volatile int usedBlockNum = 0;
extern uint32_t ExternalTextureFlashSize;

// 初始化块表：扫描NAND并构建内存状态表
void initialize_block_table() {
	int maxNum = ExternalTextureFlashSize/BLOCK_SIZE;
    int num =  maxNum> MAX_BLOCKS?MAX_BLOCKS:maxNum;
	

    for (int i = 0; i < 30; i++) {
		
		nand[i].state = GZIPBLOCK_FREE;
		#ifdef USE_GZIP_LIB
		upgrade_block(i);
		#endif
		InterGzip[i].state = GZIPBLOCK_FREE;
		InterGzip[i].initflag = false;
		InterGzip[i].dataOriginAddr = 0;
    }
}



uint8_t buffer[520];
uint8_t outbuffer[520];

bool upgrade_InterGzip_block(int block_num,uint8_t *dataOriginAddr)
{
	if(block_num >= MAX_BLOCKS) 
		return false;
		
	GzipBlockInfoSt *block = &InterGzip[block_num];
	
	BlockState State1 = block->state; 
    
	//calculate lutSize
	unsigned int lutsize = 0;//every KB
	unsigned int tmp=0,j=0;
	
	uint8_t *tempPtr;
	#ifndef CHIP_GC9002_NandFlash
	tempPtr = dataOriginAddr;
	#else
	csi_hal_internal_flash_take(0);
	csi_hal_extern_flash_read((uint32_t)dataOriginAddr, 8, (uint8_t*)buffer);
	csi_hal_internal_flash_give(0);
	tempPtr = buffer;
	#endif
	
	for(j= 0;j<4; j++)
	{
		unsigned char fc =tempPtr[j];
		tmp |=(fc<<(j*8));
	}


	unsigned long compress_type = tempPtr[1]&0x0f;
	
	lutsize =(tmp >> 12);
	if(lutsize >= 0x100)//max 256 KBlutsize = 0x100;
		lutsize = 0x100;
	block->lutSize = lutsize;
	
	uint8_t *dataPtr;
	#ifndef CHIP_GC9002_NandFlash
	dataPtr = dataOriginAddr+(block->lutSize)*1024;
	
	#else
	csi_hal_internal_flash_take(0);
	csi_hal_extern_flash_read((uint32_t)(dataOriginAddr+(block->lutSize)*1024), 256, (uint8_t*)buffer);
	csi_hal_internal_flash_give(0);
	dataPtr = buffer;
	#endif
		uint8_t checkFlag = 1;
	
	if(compress_type == 0)
	{
		if(dataPtr[0] != 0x41||dataPtr[1] != 0x48||dataPtr[2] != 0x4d||dataPtr[3] != 0x49)
		{
			checkFlag = 0;
		}
		else {
			decompress_first256bytes(dataPtr, (uint8_t*)&(block->bheader));
		}
			     
	}
	else if(compress_type == 1)
	{
		if(dataPtr[0] != 'G'||dataPtr[1] != 'I'||dataPtr[2] != 'F'||dataPtr[3] != '8')
		{
			checkFlag = 0;
		}
		else {
			memcpy((uint8_t*)&(block->bheader), dataPtr, 32);
		}
				
	}
			
	if(!checkFlag)
	{
		block->state = GZIPBLOCK_FREE;
		block->bheader.texaddr = 32;
		block->initflag = true;
		block->checkFlag = false;
		return true;
	}

	//decompress_first256bytes(dataOriginAddr+(block->lutSize)*1024, (uint8_t*)&(block->bheader));
	
	block->checkFlag = false;

	
	if((block->bheader.gzip_name[0] == 'G')&&(block->bheader.gzip_name[1] == 'I')&&(block->bheader.gzip_name[2] == 'F')&&block->bheader.gifHeight<=1080&&block->bheader.gifWidth<=1080)
	{
		block->initflag = true;
		block->state = GZIPBLOCK_USED;
		block->bheader.gzip_name[3] = block_num+'0';
		block->checkFlag = false;
	}
	else {
		block->state = GZIPBLOCK_FREE;
	}
	block->bheader.texaddr = 32;
	
	block->dataOriginAddr = (uint32_t)dataOriginAddr;
	
	return true;
}

bool upgrade_block(int block_num)
{
	
	int maxNum = ExternalTextureFlashSize/BLOCK_SIZE;
    int num =  maxNum> MAX_BLOCKS?MAX_BLOCKS:maxNum;
	
	if(block_num >= num) 
		return false;
		
	GzipBlockInfoSt *block = &nand[block_num];
	
	BlockState State1 = block->state; 
    
	//calculate lutSize
	uint32_t readlutSize = block_num*BLOCK_SIZE ;
	unsigned int lutsize = 0;//every KB
	ExternalFlashRead_fast(readlutSize, buffer, 8);
	unsigned long compress_type = buffer[1]&0x0f;
	
	unsigned int tmp=0,j=0;
	for(j= 0;j<4; j++)
	{
		unsigned char fc =buffer[j];
		tmp |=(fc<<(j*8));
	}

	lutsize =(tmp >> 12);
	if(lutsize >= 0x100)//max 256 KBlutsize = 0x100;
		lutsize = 0x100;
	block->lutSize = lutsize;
		
	uint32_t readInfoaddr = block_num*BLOCK_SIZE +(block->lutSize)*1024;
	
	//spi_nand_read_fast(readInfoaddr, buffer, 256);
	ExternalFlashRead_fast(readInfoaddr, buffer, 64);
	
	uint8_t checkFlag = 1;
	
	
	if(compress_type == 0)
	{
		if(buffer[0] != 0x41||buffer[1] != 0x48||buffer[2] != 0x4d||buffer[3] != 0x49)
		{
			checkFlag = 0;
		}
		else {
			decompress_first256bytes(buffer, (uint8_t*)&(block->bheader));
		}
			     
	}
	else if(compress_type == 1)
	{
		if(buffer[0] != 'G'||buffer[1] != 'I'||buffer[2] != 'F'||buffer[3] != '8')
		{
			checkFlag = 0;
		}
		else {
			memcpy((uint8_t*)&(block->bheader), buffer, 32);
		}
				
	}
			
	if(!checkFlag)
	{
		block->state = GZIPBLOCK_FREE;
		block->bheader.texaddr = 32;
		block->initflag = true;
		block->checkFlag = false;
		return true;
	}
	
	

	if((block->bheader.gzip_name[0] == 'G')&&(block->bheader.gzip_name[1] == 'I')&&(block->bheader.gzip_name[2] == 'F')&&block->bheader.gifHeight<=1080&&block->bheader.gifWidth<=1080)
	{
		block->state = GZIPBLOCK_USED;
		block->bheader.gzip_name[3] = block_num+'0';
		if(State1 != GZIPBLOCK_USED)
			usedBlockNum++;
	}
	else {
		block->state = GZIPBLOCK_FREE;
	}
	block->bheader.texaddr = 32;
	block->initflag = true;
	block->checkFlag = false;
	block->dataOriginAddr = block_num *BLOCK_SIZE;
	
	return true;
}



GzipBlockInfoSt* getGzipBlockInfo(int block_num,uint16_t gzipType)
{
	if(gzipType ==  GZIPTYPE_Extern)
	{
		return &nand[block_num];
	}
	else {
		return &InterGzip[block_num];
	}
	return NULL;
}

#endif