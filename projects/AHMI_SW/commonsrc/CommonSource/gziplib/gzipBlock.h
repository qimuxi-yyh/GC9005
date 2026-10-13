#ifndef __GZIPBBLOCK_H
#define __GZIPBBLOCK_H


//#include "gc90xx.h"
//#include <stdio.h>
//#include <stdlib.h>
#include <stdint.h>
//#include <string.h>
#include "stdbool.h"

#define total_size 1024*1024;
#define BLOCK_SIZE (2 * 1024 * 1024) // 2MB块大小
#define HEADER_SIZE sizeof(BlockHeader)
#define DATA_SIZE (BLOCK_SIZE - HEADER_SIZE) // 数据区大小
#define MAX_BLOCKS 64 // 最大块数量
#define GZIPTYPE_Intern  0
#define GZIPTYPE_Extern  1
typedef enum {
    GZIPBLOCK_FREE = 1,
    GZIPBLOCK_USED,
    GZIPBLOCK_BAD
} BlockState;

// 块头部结构（存储在NAND每个块开头）
typedef struct {
	char gzip_name[4];
	uint16_t gifWidth;
	uint16_t gifHeight;
	uint32_t textType;
	
	uint32_t texaddr;
	uint32_t singlesliceSize;
	uint32_t picnum;
	uint32_t delay;
	uint32_t res;
	
} BlockHeader;

typedef struct
{	
	BlockHeader bheader;
	bool initflag;
	bool checkFlag;
	BlockState state;
	uint32_t dataOriginAddr;
	uint32_t lutSize;//查找表大小
} GzipBlockInfoSt;

typedef struct
{
	uint8_t *writeBuffer;//解压地址
	uint8_t *readBuffer;//绘制地址
}Gifbuffer;
// 初始化块表：扫描NAND并构建内存状态表
void initialize_block_table() ;

bool upgrade_InterGzip_block(int block_num,uint8_t *dataOriginAddr);

bool upgrade_block(int block_num);

GzipBlockInfoSt* getGzipBlockInfo(int block_num,uint16_t gzipType);

#endif