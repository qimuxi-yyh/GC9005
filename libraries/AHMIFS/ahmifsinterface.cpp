/*
 * ahmifs.cpp
 *
 *  Created on: 2022年3月21日
 *      Author: zeyuc
 */

#include "ahmifs.h"
#include "ahmifsinterface.h"

extern void rt_kprintf(const char *fmt, ...);

AHMIFS mAHMIFS, mAHMIFS1;
int fileHandle = -1;

#ifdef __cplusplus
extern "C" {
#endif

u8 data_test[16*1024] = {1,2,3,4,5,6,7,8,9,10};
u8 dataread_test[16*1024] = {0};
u8 gzipdata_test[16*1024] = {0x0,0xc0,0x51,0x0,0xee,0x9e,0x74,0xdd,0xd8,0xb3,0x28,0x0,0x36,0x32,0x36,0x39,0x66,0x32,
                                 0x34,0x61,0x65,0x36,0x62,0x64,0x63,0x61,0x35,0x33,0x66,0x38,0x30,0x31,0x32,0x66,0x31,0x62};

extern uint32_t UPG_u32GetMaxTextureSize(void);
extern uint32_t ext_get_flash_block_size(void);

int initAHMIfs(void)
{
    SuperBlock mSuperBlock;
    int result = 0;
    int num = 0;

//    if(mAHMIFS1.mount() != 0)
//    if(1)
    {
        mSuperBlock.magic = AHMIFS_MAGIC;
        mSuperBlock.sbOffset = SuperBlockStartAddr;
        mSuperBlock.blockSize = ext_get_flash_block_size();//128*1024;
        mSuperBlock.pageSize = 2*1024;
        mSuperBlock.blockNum = UPG_u32GetMaxTextureSize() /  mSuperBlock.blockSize;
        mSuperBlock.partitions = 1;
        mSuperBlock.dataBlockNum = 1;
        mSuperBlock.dataStartAddr = SuperBlockStartAddr + mSuperBlock.blockSize;
        mSuperBlock.tempBlockNum = 1;
        mSuperBlock.partitionTable[0].partitionName = 'c';
        mSuperBlock.partitionTable[0].lookupTableAddr = SuperBlockStartAddr + mSuperBlock.blockSize;
        mSuperBlock.partitionTable[0].lookupTableBlocks = (256 * 1024) / mSuperBlock.blockSize;
//        mSuperBlock.partitionTable[0].indexAddr = SuperBlockStartAddr + 0x200;
        mSuperBlock.partitionTable[0].indexAddr = mSuperBlock.partitionTable[0].lookupTableAddr + (256 * 1024);
        mSuperBlock.partitionTable[0].indexBlocks = (256 * 1024) / mSuperBlock.blockSize;;

        //result = -1;
        result = mAHMIFS.format(&mSuperBlock);

        result = mAHMIFS1.mount();
//        if(result == 0)
//        {
//            return 0;
//        }
    }

//    result = mAHMIFS1.mount();
    if(result == 0)
    {
        //rt_enter_critical();
        //result = -1;

        rt_kprintf("write/read test.\n");

        result = mAHMIFS1.create("/c/abc.txt", 1, 16*1024);
        rt_kprintf("create fiale reslt: 0x%08x.\n", result);
        //result = -1;
//        rt_kprintf("write data number:0x%08x.\n", num);
        result = mAHMIFS1.write((u8)result, 16*1024, (u32*)&num, gzipdata_test);
        mAHMIFS1.close(result);
        rt_kprintf("write data number:0x%08x.\n", num);

        num = 0;
        //result = -1;
        result = mAHMIFS1.open("/c/abc.txt");
        rt_kprintf("open /c/abc.txt result:0x%08x.\n", result);
        rt_kprintf("mAHMIFS1.fileHandlerList[0].index.physicalAddr:0x%08x.\n", mAHMIFS1.fileHandlerList[0].index.physicalAddr);
        rt_kprintf("mAHMIFS1.fileHandlerList[0].index.logicAddr:0x%08x.\n", mAHMIFS1.fileHandlerList[0].index.logicAddr);
        rt_kprintf("mAHMIFS1.fileHandlerList[0].index.csize:0x%08x.\n", mAHMIFS1.fileHandlerList[0].index.csize);
        rt_kprintf("mAHMIFS1.fileHandlerList[0].index.size:0x%08x.\n", mAHMIFS1.fileHandlerList[0].index.size);
        rt_kprintf("mAHMIFS1.blockStatusList[0].dirtyPageNum:0x%02x.\n", mAHMIFS1.blockStatusList[0].dirtyPageNum);
        rt_kprintf("mAHMIFS1.blockStatusList[0].pageDirtyList[0]:0x%02x.\n", mAHMIFS1.blockStatusList[0].pageDirtyList[0]);
        //result = -1;
//        if(num == 0)
//        {
//            result = mAHMIFS1.seek((u8)result, 0);
//        }

        result = mAHMIFS1.read((u8)result, 16*1024, (u32*)&num, dataread_test);
        rt_kprintf("read data number:0x%08x.\n", num);

        for(uint32_t i = 0; i < 38;i++)
        {
            rt_kprintf("%02x ", dataread_test[i]);
        }
        //rt_exit_critical();

        mAHMIFS1.close(result);

        result = mAHMIFS1.create("/c/cba.txt", 1, 16*1024);
        rt_kprintf("create fiale reslt: 0x%08x.\n", result);
        gzipdata_test[0] = 0x5A;
        gzipdata_test[1] = 0xA5;
        gzipdata_test[36] = 0x78;
        //result = -1;
//        rt_kprintf("write data number:0x%08x.\n", num);
        result = mAHMIFS1.write((u8)result, 16*1024, (u32*)&num, gzipdata_test);
        mAHMIFS1.close(result);
        rt_kprintf("write data number:0x%08x.\n", num);

        num = 0;
        //result = -1;
        result = mAHMIFS1.open("/c/cba.txt");
        rt_kprintf("open /c/cba.txt result:0x%08x.\n", result);
        rt_kprintf("mAHMIFS1.fileHandlerList[0].index.physicalAddr:0x%08x.\n", mAHMIFS1.fileHandlerList[0].index.physicalAddr);
        rt_kprintf("mAHMIFS1.fileHandlerList[0].index.logicAddr:0x%08x.\n", mAHMIFS1.fileHandlerList[0].index.logicAddr);
        rt_kprintf("mAHMIFS1.fileHandlerList[0].index.csize:0x%08x.\n", mAHMIFS1.fileHandlerList[0].index.csize);
        rt_kprintf("mAHMIFS1.fileHandlerList[0].index.size:0x%08x.\n", mAHMIFS1.fileHandlerList[0].index.size);
        rt_kprintf("mAHMIFS1.blockStatusList[0].dirtyPageNum:0x%02x.\n", mAHMIFS1.blockStatusList[0].dirtyPageNum);
        rt_kprintf("mAHMIFS1.blockStatusList[0].pageDirtyList[0]:0x%02x.\n", mAHMIFS1.blockStatusList[0].pageDirtyList[0]);
        //result = -1;
//        if(num == 0)
//        {
//            result = mAHMIFS1.seek((u8)result, 0);
//        }

        result = mAHMIFS1.read((u8)result, 16*1024, (u32*)&num, dataread_test);
        rt_kprintf("read data number:0x%08x.\n", num);

        for(uint32_t i = 0; i < 38;i++)
        {
            rt_kprintf("%02x ", dataread_test[i]);
        }
        //rt_exit_critical();

        mAHMIFS1.close(result);

        result = mAHMIFS1.open("/c/abc.txt");
        rt_kprintf("open /c/abc.txt result:0x%08x.\n", result);
        rt_kprintf("mAHMIFS1.fileHandlerList[0].index.physicalAddr:0x%08x.\n", mAHMIFS1.fileHandlerList[0].index.physicalAddr);
        rt_kprintf("mAHMIFS1.fileHandlerList[0].index.logicAddr:0x%08x.\n", mAHMIFS1.fileHandlerList[0].index.logicAddr);
        rt_kprintf("mAHMIFS1.fileHandlerList[0].index.csize:0x%08x.\n", mAHMIFS1.fileHandlerList[0].index.csize);
        rt_kprintf("mAHMIFS1.fileHandlerList[0].index.size:0x%08x.\n", mAHMIFS1.fileHandlerList[0].index.size);
        rt_kprintf("mAHMIFS1.blockStatusList[0].dirtyPageNum:0x%02x.\n", mAHMIFS1.blockStatusList[0].dirtyPageNum);
        rt_kprintf("mAHMIFS1.blockStatusList[0].pageDirtyList[0]:0x%02x.\n", mAHMIFS1.blockStatusList[0].pageDirtyList[0]);
        //result = -1;
//        if(num == 0)
//        {
//            result = mAHMIFS1.seek((u8)result, 0);
//        }

        result = mAHMIFS1.read((u8)result, 16*1024, (u32*)&num, dataread_test);
        rt_kprintf("read data number:0x%08x.\n", num);

        for(uint32_t i = 0; i < 38;i++)
        {
            rt_kprintf("%02x ", dataread_test[i]);
        }
        //rt_exit_critical();

        mAHMIFS1.close(result);
    }

    rt_kprintf("finish\n");

    return -ENOENT;
}

//extern "C" int openFile(char* name, u8 compress, u32 size);

int openFile(char* name, u8 compress, u32 size, uint32_t* pLogicaddr, uint32_t* pPhysicalAddr)
{
    if(mAHMIFS1.mounted == 0)
    {
        if(initAHMIfs() != 0)
            return -ENOENT;
    }

    fileHandle = mAHMIFS1.open(name);
    if(fileHandle >= 0)
    {
        mAHMIFS1.close(fileHandle);
        mAHMIFS1.unlink(name);
        fileHandle = mAHMIFS1.create(name, compress, size);
    }
    else
    {
        fileHandle = mAHMIFS1.create(name, compress, size);
    }

     if(fileHandle >= 0)
     {
        *pLogicaddr = mAHMIFS1.fileHandlerList[fileHandle].index.logicAddr;
        *pPhysicalAddr = mAHMIFS1.fileHandlerList[fileHandle].index.physicalAddr;
        return 0;
     }

     return -ENOENT;
}

uint32_t getFileLogicAddr(void)
{
    if(fileHandle < 0)
        return 0;

    return mAHMIFS1.fileHandlerList[fileHandle].index.physicalAddr;
}

void setFileOffset(uint32_t offset)
{
    if(fileHandle < 0)
        return;

    mAHMIFS1.seek(fileHandle, offset);
}

int32_t AHMIFSFileWrite(u32 size, u32 *retLen, u8* buffer)
{
    return mAHMIFS1.write((u8)fileHandle, size, retLen, buffer);
}

int32_t AHMIFSFileRead(u32 size, u32 *retLen, u8* buffer)
{
    return mAHMIFS1.read((u8)fileHandle, size, retLen, buffer);
}

#ifdef __cplusplus
}
#endif
