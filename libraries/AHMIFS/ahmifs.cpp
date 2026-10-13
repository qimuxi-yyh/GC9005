/*
 * ahmifs.cpp
 *
 *  Created on: 2022年3月21日
 *      Author: zeyuc
 */

#include "ahmifs.h"
#include "string.h"
#include "ahmifsHeap.h"
#include "ahmifsFlash.h"
#include "nand.h"

extern void rt_kprintf(const char *fmt, ...);
/**
 * initDriver - initialize nand
 *
 * ensure nand is initialized
 *
 */
int initDriver()
{
	//nand_init();
	return 0;
}

/**
 * copyFileHandleData - copy FileHandleData from src to dst
 * @param dst: pointer to destination object
 * @param src: pointer to source object
 * return void
 *
 * read super block from the first block
 *
 */
void copyObjectData(void* dst, void* src, uint32_t size)
{
    if((NULL == src) || (NULL == dst))
    {
        return;
    }

    ahmifs_memcpy(dst, src, size);
}


/**
 * readSuperBlock - read AHMIFS super block from flash
 * @param AHMIFS*: AHMIFS structure
 * @param SuperBlock: SuperBlock structure to be received
 * return int: execution result
 *
 * read super block from the first block
 *
 */
int readSuperBlock(AHMIFS* ahmifsInfo, SuperBlock* sb)
{
	//consider super block is at 0 address
	int result = ahmifsInfo->readFromFlash(SuperBlockStartAddr, sizeof(SuperBlock), (u8*)sb);
	return result;
}


/**
 * readIndexsFromFlash - read partition indexes from flash
 * @param AHMIFS*: AHMIFS structure
 * @param char: partition name
 * @param u64: index addr
 * @param u16: index block num
 * @param IndexCache*: index cache structure
 * return int: execution result
 *
 * read specific parition indexes from flash and store in index cache
 *
 */
int readIndexsFromFlash(AHMIFS* ahmifsInfo, char partitionName, u64 indexAddr, u16 indexBlocks, IndexCache* indexCache)
{
	int result;
	//last indexBlock is reserved for journal
	u32 blockSize = ahmifsInfo->config.blockSize;
	u16 pageSize = ahmifsInfo->config.pageSize;
	u8* buf = ahmifsInfo->workBuf;
	u16 indexNum = pageSize/sizeof(Index);

	indexCache->partitionName = partitionName;

	int indexId = 0;
	for(int i=0;i<(indexBlocks-1) * blockSize/pageSize;i++)
	{
		result = ahmifsInfo->readFromFlash(indexAddr + i*pageSize, pageSize, buf);
		if(!result)
		{
			for(int j=0;j<indexNum;j++)
			{
				Index* curIndex = &(indexCache->normal[indexId]);
				Index* bufIndex = (Index*)(buf + j*sizeof(Index));

				if(isValidAHMIFSElement((*bufIndex)))
				{
					*curIndex = *bufIndex;//=memcpy
//					copyObjectData(curIndex, bufIndex, sizeof(Index));
					indexId++;
				}
			}
		}
		else
		{
			return result;
		}
	}
	indexCache->normalNum = indexId;

	indexId = 0;
	for(int i=(indexBlocks-1) * blockSize/pageSize;i<indexBlocks * blockSize/pageSize;i++)
	{
		//one page per index
		result = ahmifsInfo->readFromFlash(indexAddr + i*pageSize, sizeof(Index), buf);
		if(!result){

			Index* curIndex = &(indexCache->journal[indexId]);
			Index* bufIndex = (Index*)(buf);

			if(isValidAHMIFSElement((*bufIndex)))
			{
			    rt_kprintf("1 Magic number:0x%08x.\n", bufIndex->magic);
				*curIndex = *bufIndex;
//				copyObjectData(curIndex, bufIndex, sizeof(Index));
				indexId++;
			}
		}
		else
		{
			return result;
		}
	}
	indexCache->journalNum = indexId;

	indexId = 0;
	int gcJournalsPerPage = (ahmifsInfo->config.pageSize - sizeof(Index))/sizeof(GCJournal);
	for(int i=(indexBlocks-1) * blockSize/pageSize;i<indexBlocks * blockSize/pageSize;i++)
	{
		result = ahmifsInfo->readFromFlash(indexAddr + i*pageSize, pageSize, buf);
		if(!result)
		{
			for(int j=0;j<gcJournalsPerPage;j++)
			{
				GCJournal* curGCJournal = &(indexCache->gcJournals[indexId]);
				GCJournal* bufGCJournal = (GCJournal*)(buf + sizeof(Index) + j*sizeof(GCJournal) );

				if(isValidAHMIFSElement((*bufGCJournal)))
				{
				    rt_kprintf("2 Magic number:0x%08x.\n", bufGCJournal->magic);
					*curGCJournal = *bufGCJournal;
//					copyObjectData(curGCJournal, bufGCJournal, sizeof(GCJournal));
					indexId++;
				}
				else
				{
					//finish check gcJournals
					indexCache->gcJournalNum = indexId;
					return 0;
				}
			}
		}
		else
		{
			return result;
		}
	}

	return result;
}


/**
 * setBlockStatus - set data block status by index
 * @param AHMIFS*: AHMIFS structure
 * @param Index*: new index
 *
 * set data block page dirty by index, update block dirty pages
 *
 */
void setBlockStatus(AHMIFS* ahmifs, Index* index)
{
	u16 blockID;
	u16 startPageID;
	u16 stopPageID;
	u8* pageList;
	u16 num = 0;
	u8 rowID = 0;
	u8 columnID = 0;

	if((NULL == ahmifs) || (NULL == index))
	    return;

	if(index->physicalAddr < ahmifs->config.sbOffset)
	    return;

	blockID = (index->physicalAddr - ahmifs->config.sbOffset) / ahmifs->config.blockSize;
	startPageID = (index->physicalAddr % ahmifs->config.blockSize) / ahmifs->config.pageSize;
	stopPageID = ((index->physicalAddr + index->csize) % ahmifs->config.blockSize) / ahmifs->config.pageSize;
	pageList = ahmifs->blockStatusList[blockID].pageDirtyList;

	for(int i=startPageID;i<stopPageID;i++)
	{
		rowID = i / 8;
		columnID = i %8;
		if(pageList[rowID] & (1 << columnID))
		{
			//old pos is 1
		}
		else
		{
			pageList[rowID] |= (1 << columnID);
			num++;
		}


	}
	ahmifs->blockStatusList[blockID].dirtyPageNum += num;
}


/**
 * markDataBlockStatus - set data block status by address range
 * @param AHMIFS*: AHMIFS structure
 * @param u64: address
 * @param u32: size
 *
 * set data block page dirty by address range, update block dirty pages
 *
 */
void markDataBlockStatus(AHMIFS* ahmifsInfo, u64 addr, u32 size)
{
	for(u64 i=addr;i<addr + size;i+=ahmifsInfo->config.pageSize)
	{
		u16 blockID = i / ahmifsInfo->config.blockSize;
		u16 pageID = (i%ahmifsInfo->config.blockSize) / ahmifsInfo->config.pageSize;
		u8 rowID = pageID/8;
		u8 columnID = pageID % 8;
		if(!(ahmifsInfo->blockStatusList[blockID].pageDirtyList[rowID] & (1 << columnID)))
		{
			ahmifsInfo->blockStatusList[blockID].pageDirtyList[rowID] |= (1 << columnID);
			ahmifsInfo->blockStatusList[blockID].dirtyPageNum++;
		}
	}
}


/**
 * clearDataBlockStatus - clear data block status by address range
 * @param AHMIFS*: AHMIFS structure
 * @param u64: address
 * @param u32: size
 *
 * clear data block page dirty by address range, update block dirty pages
 *
 */
void clearDataBlockStatus(AHMIFS* ahmifsInfo, u64 addr, u32 size)
{
	for(u64 i=addr;i<addr + size;i+=ahmifsInfo->config.pageSize)
	{
		u16 blockID = i / ahmifsInfo->config.blockSize;
		u16 pageID = (i%ahmifsInfo->config.blockSize) / ahmifsInfo->config.pageSize;
		u8 rowID = pageID/8;
		u8 columnID = pageID % 8;
		if(ahmifsInfo->blockStatusList[blockID].pageDirtyList[rowID] & (1 << columnID))
		{
			ahmifsInfo->blockStatusList[blockID].pageDirtyList[rowID] ^= (1 << columnID);
			ahmifsInfo->blockStatusList[blockID].dirtyPageNum--;
		}


	}
}


/**
 * getIndexCacheByDisk - get index cache by partition
 * @param IndexCache*: index cache list
 * @param char: partition name
 * return IndexCache*: index cache ptr
 *
 */
IndexCache* getIndexCacheByDisk(IndexCache* indexCaches, char name)
{
	for(int i=0;i<MaxPartitionNum;i++)
	{
		if(indexCaches[i].partitionName == name)
		{
			return indexCaches + i;
		}
	}
	return NULL;
}


/**
 * checkBlockClean - check whether block is clean
 * @param AHMIFS*: AHMIFS structure
 * @param u16: blockID
 * @param u8*: clean flag
 * @return int: execution result
 *
 * check whether block is clean, set result to clean flag, return result if has error
 *
 */
int checkBlockClean(AHMIFS* ahmifsInfo, u16 blockID, u8* clean)
{
	u8* buf = ahmifsInfo->workBuf;

	u64 startAddr = ahmifsInfo->config.sbOffset + blockID * ahmifsInfo->config.blockSize;
	int result=0;
	for(int i=startAddr;i<startAddr+ahmifsInfo->config.blockSize;i+=ahmifsInfo->config.pageSize)
	{
		result = ahmifsInfo->readFromFlash(i, ahmifsInfo->config.pageSize, buf);
		if(result)
		{
			return result;
		}
		for(int j=0;j<ahmifsInfo->config.pageSize;j++)
		{
			if(buf[j] != 0xFF){
				*clean = 0;
				return 0;
			}
		}
	}
	*clean = 1;
	return 0;


}


/**
 * resetTempBlock - reset temp blocks
 * @param AHMIFS*: AHMIFS structure
 * @return int: execution result
 *
 * erase temp blocks, reset temp block pointer to 0
 *
 */
int resetTempBlock(AHMIFS* ahmifsInfo)
{
	int result = 0;
	int tempBlockStartID = ahmifsInfo->config.blockNum - ahmifsInfo->config.tempBlockNum;
	//erase block


	result = ahmifsInfo->eraseFlash(tempBlockStartID * ahmifsInfo->config.blockSize, ahmifsInfo->config.blockSize * ahmifsInfo->config.tempBlockNum);
	if(result){
		return result;
	}
	ahmifsInfo->tempBlockPointer = 0;
	return 0;
}

/**
 * checkTempBlockPointer - set initial temp block pointer
 * @param AHMIFS*: AHMIFS structure
 * @return int: execution result
 *
 * scan from temp block start addr, find a clean block and set temp block pointer to it, if no clean
 * temp block found, reset temp blocks
 *
 */
int checkTempBlockPointer(AHMIFS* ahmifsInfo)
{
	int result = 0;
	int tempBlockStartID = ahmifsInfo->config.blockNum - ahmifsInfo->config.tempBlockNum;

	u8 clean;
	for(int i=0;i<ahmifsInfo->config.tempBlockNum;i++)
	{
		result = checkBlockClean(ahmifsInfo, tempBlockStartID + i, &clean);
		if(result)
		{
			return result;

		}
		if(clean)
		{
			ahmifsInfo->tempBlockPointer = i;
			return 0;
		}
	}
	//no clean
	result = resetTempBlock(ahmifsInfo);
	return result;
}

/**
 * sortByLogicAddr - sort indexes by logic addr
 * @param Index**: list of index cache ptr
 * param u16: size of index cache ptr list
 *
 *
 */
void sortByLogicAddr(Index** commitedIndexCache, u16 size)
{
	//simple bubble sort
	//ascend
	Index* temp;
	for(int i=0;i<size-1;i++)
	{

		for(int j=0;i<size-i-1;j++)
		{
			if(commitedIndexCache[j]->logicAddr > commitedIndexCache[j+1]->logicAddr)
			{
				temp =commitedIndexCache[j];
				commitedIndexCache[j] = commitedIndexCache[j+1];
				commitedIndexCache[j+1] = temp;
			}
		}
	}
}

/**
 * sortByPhysicalAddr - sort indexes by physical addr
 * @param Index**: list of index cache ptr
 * param u16: size of index cache ptr list
 *
 *
 */
void sortByPhysicalAddr(Index** commitedIndexCache, u16 size)
{
	//simple bubble sort
	//ascend
	Index* temp;
	for(int i=0;i<size-1;i++)
	{

		for(int j=0;i<size-i-1;j++)
		{
			if(commitedIndexCache[j]->physicalAddr > commitedIndexCache[j+1]->physicalAddr)
			{
				temp =commitedIndexCache[j];
				commitedIndexCache[j] = commitedIndexCache[j+1];
				commitedIndexCache[j+1] = temp;
			}
		}
	}
}

/**
 * copyBlockUsefulData - copy block useful data to temp block
 * @param AHMIFS*: AHMIFS structure
 * @param u64: addr of useful data
 * @param u32: size of useful data
 * @param u64: target address copy to
 * @return int: execution result
 *
 * copy useful data from addr and write to target addr
 *
 */
int copyBlockUsefulData(AHMIFS* ahmifsInfo, u64 addr, u32 size, u64 targetAddr)
{
	u16 pageSize = ahmifsInfo->config.pageSize;
	u16 padding = addr % pageSize;
	u16 count = (size + padding + pageSize - 1)/pageSize;
	u64 curStart;
	u32 curSize;
	u8* buf = ahmifsInfo->workBuf;
	int result = 0;
	for(int i=0;i<count;i++)
	{
		if(i==0)
		{
			curStart = addr;
			curSize = pageSize - padding;
		}
		else
		{
			curStart = addr - padding + i * pageSize;
			curSize = pageSize;
		}
		if(curStart + curSize > addr + size){
			curSize = addr + size - curStart;
		}
		result = ahmifsInfo->readFromFlash(curStart, curSize, buf);
		if(result)
		{
			return result;
		}
		result = ahmifsInfo->writeToFlash(targetAddr,curSize, buf);
		if(result)
		{
			return result;
		}
		targetAddr += curSize;
	}
	return result;
}



/**
 * getPartitionTableEntry - get partition table by parition name
 * @param AHMIFS*: AHMIFS structure
 * @param char: partition name
 * @return PartitionTableEntry*: parition table ptr
 *
 *
 */
PartitionTableEntry* getPartitionTableEntry(AHMIFS* ahmifsInfo, char disk)
{
	PartitionTableEntry* partitionTable = ahmifsInfo->config.partitionTable;
	for(int i=0;i<ahmifsInfo->config.partitions;i++)
	{
		if(partitionTable[i].partitionName == disk)
		{
			return partitionTable + i;
		}
	}
	return NULL;
}


/**
 * getIndexInNormal - get index pos in index cache normal list by hash
 * @param AHMIFS*: AHMIFS structure
 * @param u32: hash of index
 * @return int: index pos in normal list
 *
 *
 */
int getIndexInNormal(IndexCache* curIndexCache, u32 hash)
{
	for(int i=0;i<curIndexCache->normalNum;i++)
	{
		if(curIndexCache->normal[i].hash == hash)
		{
			return i;
		}
	}
	return -1;
}


/**
 * mergeIndexAndCalculateShouldDeleteIndex - merge disk normal index and journal index, calculate indexes should be deleted
 * @param AHMIFS*: AHMIFS structure
 * @param char: disk name
 * @param Index**: pointers of indexes should be deleted
 * @param int*: number of indexes should be deleted
 * @return int: execution result
 *
 *
 */
int mergeIndexAndCalculateShouldDeleteIndex(AHMIFS* ahmifsInfo, char disk, Index** shouldDeleteIndex, int* deleteNum)
{
	IndexCache* curIndexCache = getIndexCacheByDisk(ahmifsInfo->indexCache, disk);




	//Index* shouldDeleteIndex[MaxFileNum];
	int shouldDeleteIndexNum = 0;

	int result = 0;

	int oldPos;
	for(int i=0;i<curIndexCache->journalNum;i++)
	{
		Index* curJournal = &(curIndexCache->journal[i]);
		switch( curJournal->journalType){
			case CREATE:
				oldPos = getIndexInNormal(curIndexCache, curJournal->hash);
				if(oldPos==-1)
				{
					curIndexCache->normal[curIndexCache->normalNum] = *curJournal;
					curIndexCache->normalNum++;
				}
				else
				{
					//exist
					shouldDeleteIndex[shouldDeleteIndexNum++] = curIndexCache->normal + oldPos;
					curIndexCache->normal[oldPos] = *curJournal;
				}
				break;
			case RENAME:
				oldPos = getIndexInNormal(curIndexCache, curJournal->oldHash);
				if(oldPos==-1)
				{

				}
				else
				{
					//exist
					//shouldDeleteIndex.push(curIndexCache.normal[oldPos])
					curIndexCache->normal[oldPos] = *curJournal;
				}
				break;
			case DELETE:
				oldPos = getIndexInNormal(curIndexCache, curJournal->hash);
				if(oldPos==-1)
				{
					// curIndexCache.normal.push(curJournal)
				}
				else
				{
					//exist
					shouldDeleteIndex[shouldDeleteIndexNum++] = curIndexCache->normal + oldPos;

					for(int j=oldPos;j<curIndexCache->normalNum;j++)
					{
						curIndexCache->normal[oldPos] = curIndexCache->normal[oldPos+1];
					}
					curIndexCache->normalNum--;
				}
				break;
		}
	}

	curIndexCache->journalNum = 0;
	*deleteNum = shouldDeleteIndexNum;
	return 0;
}

/**
 * deallocateAllSpace - deallocate disk logic space and physical space
 * @param AHMIFS*: AHMIFS structure
 * @param char: disk name
 * @return int: execution result
 *
 *
 */
int deallocateAllSpace(AHMIFS* ahmifsInfo, char disk)
{
	int result = 0;
	PartitionTableEntry* partitionTableEntry =  getPartitionTableEntry(ahmifsInfo, disk);
	u64 lookupTableAddr = partitionTableEntry->lookupTableAddr;

	Index* shouldDeleteIndex[MaxFileNum];
	int shouldDeleteIndexNum = 0;
	mergeIndexAndCalculateShouldDeleteIndex(ahmifsInfo, disk, shouldDeleteIndex, &shouldDeleteIndexNum);
	//delete physical addr
	sortByPhysicalAddr(shouldDeleteIndex, shouldDeleteIndexNum);


	int oldBlockID = -1;
	Sequence eraseSequences[MaxFileNum];
	u16 eraseSequenceNum = 0;

	u32 blockSize = ahmifsInfo->config.blockSize;

	for(int i=0;i<shouldDeleteIndexNum;i++)
	{
		u64 startAddr = shouldDeleteIndex[i]->physicalAddr + ahmifsInfo->config.dataStartAddr;
		u64 endAddr = startAddr + shouldDeleteIndex[i]->csize;
		int blockID = startAddr / blockSize;

		u64 blockEndAddr;
		if(oldBlockID == -1)
		{
			oldBlockID = blockID;
		}
		startAddr = max_t(u64, startAddr, oldBlockID*blockSize);

		blockEndAddr = (oldBlockID+1) * blockSize;

		if( endAddr < blockEndAddr )
		{
			eraseSequences[eraseSequenceNum].values[0] = startAddr;
			eraseSequences[eraseSequenceNum].values[1] = endAddr;
			eraseSequenceNum++;
		}
		else if(endAddr == blockEndAddr)
		{
			//dealloc
			eraseSequences[eraseSequenceNum].values[0] = startAddr;
			eraseSequences[eraseSequenceNum].values[1] = endAddr;
			eraseSequenceNum++;

			result = ahmifsInfo->deallocateSpace(disk, eraseSequences, eraseSequenceNum, 1);
			if(result)
			{
				return result;
			}
			eraseSequenceNum = 0;
			oldBlockID = -1;
		}
		else
		{

			eraseSequences[eraseSequenceNum].values[0] = startAddr;
			eraseSequences[eraseSequenceNum].values[1] = blockEndAddr;
			eraseSequenceNum++;

			result = ahmifsInfo->deallocateSpace(disk, eraseSequences, eraseSequenceNum, 1);
			if(result)
			{
				return result;
			}

			oldBlockID = blockID + 1;
			i--;
		}



	}
	//deallocate remaining eraseSequence
	result = ahmifsInfo->deallocateSpace(disk, eraseSequences, eraseSequenceNum, 1);
	if(result)
	{
		return result;
	}


	//delete logic space


	sortByLogicAddr(shouldDeleteIndex, shouldDeleteIndexNum);

	oldBlockID = -1;

	eraseSequenceNum = 0;

	for(int i=0;i<shouldDeleteIndexNum;i++)
	{
		u64 startAddr = lookupTableAddr + (shouldDeleteIndex[i]->logicAddr) / (16*1024) * 4;
		u64 endAddr = startAddr + (shouldDeleteIndex[i]->size / LogicChunkSize) * sizeof(LookupTableEntry);
		int blockID = startAddr / blockSize;

		u64 blockEndAddr;
		if(oldBlockID == -1){
			oldBlockID = blockID;
		}
		startAddr = max_t(u64, startAddr, oldBlockID*blockSize);

		blockEndAddr = (oldBlockID+1) * blockSize;

		if( endAddr < blockEndAddr )
		{
			eraseSequences[eraseSequenceNum].values[0] = startAddr;
			eraseSequences[eraseSequenceNum].values[1] = endAddr;
			eraseSequenceNum++;
		}
		else if(endAddr == blockEndAddr)
		{
			//dealloc
			eraseSequences[eraseSequenceNum].values[0] = startAddr;
			eraseSequences[eraseSequenceNum].values[1] = endAddr;
			eraseSequenceNum++;
			result = ahmifsInfo->deallocateSpace(disk, eraseSequences, eraseSequenceNum, 0);
			if(result)
			{
				return result;
			}
			eraseSequenceNum = 0;
			oldBlockID = -1;
		}
		else
		{
			eraseSequences[eraseSequenceNum].values[0] = startAddr;
			eraseSequences[eraseSequenceNum].values[1] = blockEndAddr;
			eraseSequenceNum++;

			result = ahmifsInfo->deallocateSpace(disk, eraseSequences, eraseSequenceNum,0);
			if(result)
			{
				return result;
			}

			oldBlockID = blockID + 1;
			i--;
		}



	}

	//deallocate remaining eraseSequence
	result = ahmifsInfo->deallocateSpace(disk, eraseSequences, eraseSequenceNum, 0);
	return result;

}


/**
 * saveIndexesToTemp - save index to temp blocks
 * @param AHMIFS*: AHMIFS structure
 * @param char: disk name
 * @param u64*: save start addr
 * @param u64*: save length
 * @return int: execution result
 *
 *
 */
int saveIndexesToTemp(AHMIFS* ahmifsInfo, char disk, u64 *saveStartAddr, u64 *saveLen)
{



	int result = 0;
	//write indexes

	// curIndexCache.normal

	PartitionTableEntry* partitionTableEntry =  getPartitionTableEntry(ahmifsInfo, disk);
	//last index block is journal block
	u64 indexAddr = partitionTableEntry->indexAddr;
	u32 blockSize = ahmifsInfo->config.blockSize;

	if(ahmifsInfo->config.tempBlockNum - ahmifsInfo->tempBlockPointer < partitionTableEntry->indexBlocks -1){
		//reset
		result = resetTempBlock(ahmifsInfo);
		if(result){
			return result;
		}
	}
	u64 tempBlockAddr = (ahmifsInfo->config.blockNum - ahmifsInfo->config.tempBlockNum + ahmifsInfo->tempBlockPointer)*ahmifsInfo->config.blockSize;
	//erase


//	int result = ahmifsInfo->eraseFlash(indexAddr, blockSize * (partitionTableEntry->indexBlocks));
//	if(result)
//	{
//		return result;
//	}

	//write
//        var writeBuffer = new Uint8Array(ahmifsInfo.config.pageSize)
//        writeBuffer.fill(0xFF)
//        var indexLen = len(new Index())
//        var batchSize = 0
//        var batchBuffer = writeBuffer
//        var writeAddr = indexAddr
//        var indexBuffer = new Uint8Array(indexLen)
//        for(var i=0;i<curIndexCache.normal.length;i++){
//            var curIndex = curIndexCache.normal[i]
//            curIndex.toBuffer(indexBuffer)
//            copyBuffer(batchBuffer,indexBuffer,0)
//            batchSize += indexLen
//            batchBuffer = batchBuffer.subarray(indexLen)
//            if(batchSize == ahmifsInfo.config.pageSize){
//                ahmifsInfo.writeToFlash(writeAddr, batchSize, writeBuffer)
//                writeAddr += batchSize
//                batchSize = 0
//                writeBuffer.fill(0xFF)
//                batchBuffer = writeBuffer
//            }
//        }
//        if(batchSize){
//            ahmifsInfo.writeToFlash(writeAddr, batchSize, writeBuffer)
//        }
	IndexCache* curIndexCache = getIndexCacheByDisk(ahmifsInfo->indexCache, disk);
	u64 len = curIndexCache->normalNum * sizeof(Index);

	result = ahmifsInfo->writeToFlash(tempBlockAddr, len, (u8*)curIndexCache->normal);

	*saveStartAddr = tempBlockAddr;
	*saveLen = len;

	return result;

}


/**
 * eraseIndexBlocks - erase index blocks except journal block
 * @param AHMIFS*: AHMIFS structure
 * @param char: disk name
 * @return int: execution result
 *
 *
 */
int eraseIndexBlocks(AHMIFS* ahmifsInfo, char disk)
{
    //erase index block
	PartitionTableEntry* partitionTableEntry =  getPartitionTableEntry(ahmifsInfo, disk);
	//last index block is journal block
	u64 indexAddr = partitionTableEntry->indexAddr;
	u32 blockSize = ahmifsInfo->config.blockSize;
	return ahmifsInfo->eraseFlash(indexAddr, blockSize * (partitionTableEntry->indexBlocks-1));
}

/**
 * eraseJournalBlock - erase journal block
 * @param AHMIFS*: AHMIFS structure
 * @param char: disk name
 * @return int: execution result
 *
 *
 */
int eraseJournalBlock(AHMIFS* ahmifsInfo, char disk){
	//erase index block
	PartitionTableEntry* partitionTableEntry =  getPartitionTableEntry(ahmifsInfo, disk);
	//last index block is journal block
	u64 indexAddr = partitionTableEntry->indexAddr;
	u32 blockSize = ahmifsInfo->config.blockSize;
	return ahmifsInfo->eraseFlash(indexAddr + blockSize * (partitionTableEntry->indexBlocks-1), blockSize );
}

/**
 * flushJournals - flush journals to flash
 * @param AHMIFS*: AHMIFS structure
 * @param char: partition name
 * @return int: execution result
 *
 * merge journals and normal indexes, find files to be deleted, deallocate logic and physical space,
 * write indexes to flash
 *
 */
int flushJournals(AHMIFS* ahmifsInfo, char disk)
{
	int result = 0;

	deallocateAllSpace(ahmifsInfo, disk);

	//
//	if(crash == JournalTypes.deallocatedSpace){
//		throw new Error('crashed in deallocate space')
//	}
	result = ahmifsInfo->writeGCJournal(disk, deallocatedAllSpace, 0, 0);
	if(result)
	{
		return result;
	}

	//write indexes

	// curIndexCache.normal
	//write to temp block
	u64 saveStartAddr = 0;
	u64 saveLen = 0;
	saveIndexesToTemp(ahmifsInfo, disk, &saveStartAddr, &saveLen);


//	if(crash == JournalTypes.savedIndexBlock){
//		throw new Error('crashed in save index block')
//	}
	result = ahmifsInfo->writeGCJournal(disk, savedIndexBlock, saveStartAddr, saveLen);
	if(result)
	{
		return result;
	}

	result = eraseIndexBlocks(ahmifsInfo, disk);
	if(result)
	{
		return result;
	}

//	if(crash == JournalTypes.erasedIndexBlock){
//		throw new Error('crashed in erase index block')
//	}
	result = ahmifsInfo->writeGCJournal(disk, erasedIndexBlock, 0, 0);
	if(result)
	{
		return result;
	}

	PartitionTableEntry* partitionTableEntry =  getPartitionTableEntry(ahmifsInfo, disk);
	u64 indexAddr = partitionTableEntry->indexAddr;
	result = copyBlockUsefulData(ahmifsInfo, saveStartAddr, saveLen, indexAddr);
	if(result)
	{
		return result;
	}

//	if(crash == JournalTypes.restoredIndexBlock){
//		throw new Error('crashed in restore index')
//	}
	result = ahmifsInfo->writeGCJournal(disk, restoredIndexBlock, 0, 0);
	if(result)
	{
		return result;
	}

	// erase journals
	result = eraseJournalBlock(ahmifsInfo, disk);
	if(result)
	{
		return result;
	}
	IndexCache* curIndexCache = getIndexCacheByDisk(ahmifsInfo->indexCache, disk);
	curIndexCache->gcJournalNum = 0;

	return 0;

}

/**
 * restoreFromCrash - restore flash from crash by gc journals
 * @param AHMIFS*: AHMIFS structure
 * @param char: disk name
 * @return int: execution result
 *
 *
 */
int restoreFromCrash(AHMIFS* ahmifsInfo, char disk){
	int result;
	u64 saveStartAddr=0;
	u64 saveLen=0;
	PartitionTableEntry* partitionTableEntry;
	IndexCache* curIndexCache = getIndexCacheByDisk(ahmifsInfo->indexCache, disk);
	//check whether need restore
	if(curIndexCache->gcJournalNum){

	}
	else if(curIndexCache->journalNum  == ahmifsInfo->config.blockSize/ahmifsInfo->config.pageSize)
	{
		GCJournal gcJournal;
		gcJournal.magic = AHMIFS_MAGIC;
		gcJournal.type = willDeallocateAllSpace;
		curIndexCache->gcJournals[curIndexCache->gcJournalNum++] = gcJournal;
	}
	else
	{
		//no need
		return 0;
	}

	GCJournal curGCJournal = curIndexCache->gcJournals[curIndexCache->gcJournalNum-1];
	u64 indexAddr=0;
	// return 0
	switch(curGCJournal.type){
		case savedBlock:
	    case erasedBlock:
	    case restoredBlock:
			if(curGCJournal.type == erasedBlock || curGCJournal.type == savedBlock)
			{
				//erase again

				//erase block

				result = ahmifsInfo->eraseFlash(curGCJournal.arg1, ahmifsInfo->config.blockSize );
				if(result)
				{
					return result;
				}
			}
		case willDeallocateAllSpace:
			curIndexCache->gcJournalNum -= 1;
			deallocateAllSpace(ahmifsInfo, disk);

			//
			result = ahmifsInfo->writeGCJournal(disk, deallocatedAllSpace, 0, 0);
			if(result)
			{
				return result;
			}
		case deallocatedAllSpace:
			if(curGCJournal.type == deallocatedAllSpace){
				Index* shouldDeleteIndex[MaxFileNum];
				int shouldDeleteIndexNum = 0;
				mergeIndexAndCalculateShouldDeleteIndex(ahmifsInfo, disk, shouldDeleteIndex, &shouldDeleteIndexNum);
			}
			result = saveIndexesToTemp(ahmifsInfo, disk, &saveStartAddr, &saveLen);
			if(result)
			{
				return result;
			}


			result = ahmifsInfo->writeGCJournal(disk, savedIndexBlock, saveStartAddr, saveLen);
			if(result)
			{
				return result;
			}
		case savedIndexBlock:
			result = eraseIndexBlocks(ahmifsInfo, disk);
			if(result)
			{
				return result;
			}
			result = ahmifsInfo->writeGCJournal(disk, erasedIndexBlock, 0, 0);
			if(result)
			{
				return result;
			}
		case erasedIndexBlock:
			//erased index block, but not restored
			if(!saveStartAddr && !saveLen){
				if(curIndexCache->gcJournalNum-2 >= 0)
				{
					GCJournal savedIndexJournal = curIndexCache->gcJournals[curIndexCache->gcJournalNum-2];
					if(savedIndexJournal.type == savedIndexBlock)
					{
						saveStartAddr = savedIndexJournal.arg1;
						saveLen = savedIndexJournal.arg2;
					}else{
						return -EAHMIFSINVALIDGCARGS;
					}
				}
				else
				{
					return -EAHMIFSINVALIDGCARGS;
				}


			}

			partitionTableEntry =  getPartitionTableEntry(ahmifsInfo, disk);
			indexAddr = partitionTableEntry->indexAddr;
			result = copyBlockUsefulData(ahmifsInfo, saveStartAddr, saveLen, indexAddr);
			if(result)
			{
				return result;
			}

			result = ahmifsInfo->writeGCJournal(disk, restoredIndexBlock, 0, 0);
			if(result)
			{
				return result;
			}
		case restoredIndexBlock:
			//restored index block but not erase journal
			result = eraseJournalBlock(ahmifsInfo, disk);
			if(result)
			{
				return result;
			}
			curIndexCache->gcJournalNum = 0;
			break;

		default:
			return -EAHMIFSINVALIDGCARGS;
	}

	//reread
	partitionTableEntry =  getPartitionTableEntry(ahmifsInfo, disk);
	result = readIndexsFromFlash(ahmifsInfo, partitionTableEntry->partitionName, partitionTableEntry->indexAddr, partitionTableEntry->indexBlocks, curIndexCache);

	return result;




}

/**
 * nameToHash - calculate hash of name
 * @param u8*: name
 * @param u32: len of name
 * @return u32: hash
 *
 * if len is 0, calculate by \0 of name, otherwise calculate by size
 *
 */
u32 nameToHash(u8* name, u32 len = 0) {

	u32 hash = 0;
	u8 limit = 32;
	if(len)
	{
		while (len-- && limit--)
		{
			hash = (hash << 4) | (hash >> 28);
			hash ^= *(name++);
		}
	}
	else
	{
		while (*name && limit--)
		{
			hash = (hash << 4) | (hash >> 28);
			hash ^= *(name++);
		}
	}

	return hash;
}

/**
 * getFilePath - get parition name and file name from full path name
 * @param char*: full path name
 * @param char*: partition name ptr
 * @param char**: file name ptr
 * @return int: execution result
 *
 * full path is like /c/a.txt
 *
 */
int getFilePath(char* fullName, char* disk, char** fileName)
{
//	/c/a.txt

	int i = 0;
	while(fullName[i]!=0)
	{
		if(i==0 && fullName[i]!='/')
		{
			return -ENOENT;
		}
		else if(i==1)
		{
			*disk = fullName[i];
		}
		else if(i==2 && fullName[i]!='/')
		{
			return -ENOENT;
		}
		else if(i > 2 && fullName[i]!='/')
		{
			*fileName = fullName + i;
			return 0;
		}
		i++;
	}

	return -ENOENT;

}


/**
 * copyToIndexName - copy file name to index name
 * @param char*: index name ptr
 * @param char*: file name
 * @return int: execution result
 *
 * index name has a size limit
 *
 */
void copyToIndexName(char* indexName, char* fileName)
{
	int len = 0;
	while(*(fileName+len) && len < 32)
	{
		*(indexName+len) = *(fileName+len);
		len++;
	}
}

/**
 * addToFileHandleList - add a new file handle data
 * @param AHMIFS*: AHMIFS structure
 * @param FileHandleData*: file handle data ptr
 * @return int: execution result
 *
 * check if there is blank pos for a new file handle data, if not, return error, otherwise
 * copy this file handle data to blank pos
 *
 */
int addToFileHandleList(AHMIFS*ahmifsInfo, FileHandleData* fileHandleData)
{
	FileHandleData* fileHandlerList = ahmifsInfo->fileHandlerList;
	int blankPos = -1;
	for(int i=0;i<MaxFileHandleNum;i++)
	{
		if((fileHandlerList[i].index.hash == fileHandleData->index.hash) && (fileHandlerList[i].status))
		{
			return i;
		}
		if(!fileHandlerList[i].status && blankPos == -1)
		{
			blankPos = i;
			break;
		}
	}
	if(blankPos == -1){
		//no empty fileHandle
		return -EAHMIFSBADHANDLE;
	}
	else
	{
		fileHandlerList[blankPos] = *fileHandleData;
//	    copyObjectData(&fileHandlerList[blankPos], fileHandleData, sizeof(FileHandleData));
		fileHandlerList[blankPos].status = 1;

		return blankPos;
	}
}


/**
 * getCacheIndex - get file committed index from cache
 * @param AHMIFS*: AHMIFS structure
 * @param char: disk
 * @param char*: file name
 * @param Index*: committed index ptr
 * @return int: execution result
 *
 * find index from index cache normal list and journal list, merge these indexes to get final index
 *
 */
int getCacheIndex(AHMIFS* ahmifsInfo, char disk, char* fileName, Index** committedIndex)
{
	IndexCache* curIndexCache = getIndexCacheByDisk(ahmifsInfo->indexCache, disk);
	u32 fileNameHash = nameToHash((u8*)fileName);

	Index* index = NULL;
	for(int i=0;i<curIndexCache->normalNum;i++)
	{
		if(fileNameHash == curIndexCache->normal[i].hash)
		{
			index = curIndexCache->normal + i;
			break;
		}
	}
	for(int i = 0;i<curIndexCache->journalNum;i++)
	{
		if(fileNameHash == curIndexCache->journal[i].hash || fileNameHash == curIndexCache->journal[i].oldHash)
		{
			switch(curIndexCache->journal[i].journalType)
			{
				case CREATE:
					//overrite
					index = curIndexCache->journal + i;
					break;
				case RENAME:
					//rename
					if(fileNameHash == curIndexCache->journal[i].hash){
						index = curIndexCache->journal + i;
					}else{
						//overwritten
						index = NULL;
					}

					break;
				case DELETE:
					//delete
					index = curIndexCache->journal + i;
					break;
			}
		}
	}
	*committedIndex = index;
	return 0;
}

/**
 * readSingleLookupTableEntry - read single lookup table entry
 * @param AHMIFS*: AHMIFS structure
 * @param u64: lookup table start addr
 * @param u64: logic addr
 * @param u8*: lookup table entry buffer
 * @return int: execution result
 *
 * read single lookup table entry from flash by lookup table start addr and logic addr
 *
 */
int readSingleLookupTableEntry(AHMIFS* ahmifsInfo, u64 lookupTableAddr, u64 logicAddr, u8* lookupTableBuffer)
{
	u64 offset = (logicAddr/LogicChunkSize) * sizeof(LookupTableEntry);
	int result = ahmifsInfo->readFromFlash(lookupTableAddr + offset, sizeof(LookupTableEntry), lookupTableBuffer);
	return result;
}


/**
 * readSingleLookupTableEntryData - read single lookup table entry corresponding physical data
 * @param AHMIFS*: AHMIFS structure
 * @param char: partition name
 * @param u64: logic addr
 * @param u8*: buffer ptr
 * @return int: execution result
 *
 * read single lookup table entry from flash, read physical data by its physical addr and compressed size
 *
 */
int readSingleLookupTableEntryData(AHMIFS* ahmifsInfo,char disk, u64 logicAddr, u8* buffer)
{
	PartitionTableEntry* partitionTableEntry = getPartitionTableEntry(ahmifsInfo, disk);
	if(!partitionTableEntry)
	{
		return -EIO;
	}

	u64 lookupTableAddr = partitionTableEntry->lookupTableAddr;

	LookupTableEntry lookupTableEntry;

	int result = readSingleLookupTableEntry(ahmifsInfo, lookupTableAddr, logicAddr, (u8*)(&lookupTableEntry));
	if(result)
	{
		return result;
	}

	u64 physicalAddr = getPhysicalAddr(lookupTableEntry);
	if(lookupTableEntry.mode & 0x1)
	{
		u8* compressedBuffer;
		u16 csize;

		rt_kprintf("ahmifsInfo->config.dataStartAddr:%08x.\n", *(uint32_t *)(&ahmifsInfo->config.dataStartAddr));
		rt_kprintf(" physicalAddr:%08x.\n", *(uint32_t *)(&physicalAddr));
		compressedBuffer = ahmifsInfo->workBuf;
		result = ahmifsInfo->readFromFlash(ahmifsInfo->config.dataStartAddr + physicalAddr, lookupTableEntry.compressedSize * 1024, compressedBuffer);
		if(result)
		{
			return result;
		}

		result = ahmifsInfo->decompressChunk(compressedBuffer, lookupTableEntry.compressedSize * 1024, buffer, &csize);
		if(result)
		{
			return result;
		}

		rt_kprintf(" logicAddr:%08x.\n", *(uint32_t *)(&logicAddr));
		rt_kprintf(" LogicChunkSize:%08x.\n", LogicChunkSize);
		if(logicAddr%LogicChunkSize)
		{
		    for(int i = 0; i < csize; i++)
		    {
		        if(i < (csize - (logicAddr%LogicChunkSize))){
		            buffer[i] = buffer[i + (logicAddr%LogicChunkSize)];
		        }else{
		            buffer[i] = 0;
                }
		    }
		}
	}
	else
	{
		result = ahmifsInfo->readFromFlash(ahmifsInfo->config.dataStartAddr + physicalAddr + logicAddr%LogicChunkSize, lookupTableEntry.compressedSize * 1024, buffer);
		if(result)
		{
			return result;
		}
	}

	return 0;
}

/**
 * writeSingleLookupTableEntryData - write single lookup table entry corresponding physical data
 * @param AHMIFS*: AHMIFS structure
 * @param char: partition name
 * @param u64: logic addr
 * @param u64: physical addr
 * @param u8*: buffer ptr
 * @param u8: should compress
 * @param u8*: retLen ptr
 * @return int: execution result
 *
 * write single lookup table entry corresponding data to flash with compress option, write lookup table entry to flash,
 * return write len
 *
 */
int writeSingleLookupTableEntryData(AHMIFS* ahmifsInfo, char disk, u64 logicAddr, u64 physicalAddr, u8*buffer, u8 shouldCompress, u32* retLen)
{
	*retLen = 0;
	PartitionTableEntry* partitionTableEntry = getPartitionTableEntry(ahmifsInfo, disk);
	if(!partitionTableEntry)
	{
		return -EIO;
	}

	u64 lookupTableAddr = partitionTableEntry->lookupTableAddr;
	rt_kprintf("lookupTableAddr:%08x.\n", *(uint32_t *)(&lookupTableAddr));

	//make lookup table entry
	u8* compressedBuffer;
	u16 csize;
	int result = 0;
	if(shouldCompress)
	{
//	    rt_kprintf("uncompress data.\n");
//	    for(uint32_t i = 0; i < 128; i++)
//	    {
//	         rt_kprintf("%02x ", buffer[i]);
//	    }
//	    rt_kprintf("\n");
		compressedBuffer = ahmifsInfo->workBuf;
		result = ahmifsInfo->compressChunk(buffer, (u16)LogicChunkSize, compressedBuffer, &csize);
		rt_kprintf("csize:%08x.\n", csize);
//		for(uint32_t i = 0; i < csize; i++)
//		{
//		    rt_kprintf("%02x ", compressedBuffer[i]);
//		}
//		rt_kprintf("\n");
		if(result)
		{
			return result;
		}
	}else{
		compressedBuffer = buffer;
		csize = LogicChunkSize;
	}

	u64 lookupTableEntryOffset = logicAddr/LogicChunkSize * sizeof(LookupTableEntry);

	//write to physical first
	u64 dataStartAddr = ahmifsInfo->config.dataStartAddr;
	result = ahmifsInfo->writeToFlash(physicalAddr + dataStartAddr, csize, compressedBuffer);
	if(result){
		return result;
	}
	*retLen = csize;

	//write lookupTableEntry
	LookupTableEntry lookupTableEntry; //= new LookupTableEntry(csize/1024, physicalAddr >> 16, shouldCompress ? 1:0, physicalAddr & 0xFFFF)
	lookupTableEntry.compressedSize = csize/1024;
	lookupTableEntry.addr_low = physicalAddr & 0xFFFF;
	lookupTableEntry.mode = (shouldCompress ? 1 : 0) | ((physicalAddr >> 16) << 4);

	result = ahmifsInfo->writeToFlash(lookupTableAddr + lookupTableEntryOffset, sizeof(LookupTableEntry), (u8*)(&lookupTableEntry));
	if(result){
		return result;
	}
	return 0;
}

/**
 * AHMIFS - init
 *
 * init AHMIFS structure
 *
 */
AHMIFS::AHMIFS() {
	//init file handle list
	this->mounted = 0;
	this->mtd = NULL;
	this->workBuf = NULL;
	this->tempBlockPointer = 0;
	this->blockStatusList = NULL;
	for(int i=0;i<MaxFileHandleNum;i++)
	{
		this->fileHandlerList[i].status = 0;
	}

}

/**
 * ~AHMIFS - uninit
 *
 * uninit AHMIFS structure
 *
 */
AHMIFS::~AHMIFS() {
	// TODO Auto-generated destructor stub
	this->unmount();
	this->mtd = NULL;
	this->workBuf = NULL;
	this->tempBlockPointer = 0;
	this->blockStatusList = NULL;
}


/**
 * format - format disk
 * @param SuperBlock*:config of AHMIFS
 * @return int: execution result
 * format disk with config, write config to super block
 *
 */
int AHMIFS::format(SuperBlock *config)
{
	int result = 0;

	//write config to sb
	if(config->magic != AHMIFS_MAGIC)
	{
		return -EINVAL;
	}

	if(!config->blockSize)
	{
		return -EINVAL;
	}

	if(!config->pageSize || config->pageSize > config->blockSize)
	{
		return -EINVAL;
	}

	if(!config->blockNum)
	{
		return -EINVAL;
	}

	if(!config->partitions || !config->partitionTable ||  config->partitions > MaxPartitionNum)
	{
		return -EINVAL;
	}
//	if(!config.tempBlockNum){
//		return ERROR_CODES.InvalidArgument
//	}

	result = initDriver();
	if(result)
	{
		return result;
	}

	mtd = get_nand_dev_by_index(0);

	this->config.magic = config->magic;
	this->config.sbOffset = config->sbOffset;
	this->config.blockSize = config->blockSize;
	this->config.pageSize = config->pageSize;
	this->config.blockNum = config->blockNum;
	this->config.partitions = config->partitions;
	this->config.dataBlockNum = config->dataBlockNum;
	this->config.dataStartAddr = config->dataStartAddr;
	this->config.partitionTable[0].partitionName = config->partitionTable[0].partitionName;
	this->config.partitionTable[0].lookupTableAddr = config->partitionTable[0].lookupTableAddr;
	this->config.partitionTable[0].lookupTableBlocks = config->partitionTable[0].lookupTableBlocks;
	this->config.partitionTable[0].indexAddr = config->partitionTable[0].indexAddr;
	this->config.partitionTable[0].indexBlocks = config->partitionTable[0].indexBlocks;

	//erase blockNum space
	result = this->eraseFlash(config->sbOffset, config->blockNum * config->blockSize);
	if(result)
	{
		return result;
	}

	//write sb
	result = this->writeToFlash(config->sbOffset, sizeof(SuperBlock), (u8*)config);

	return result;
}


/**
 * mount - mount disk
 * @return int: execution result
 * read super block and load config, int workBuf/index cache/blockStatus list and etc with config
 *
 */
int AHMIFS::mount()
{
	int result = 0;
	Index tempIndex;

	if(this->mounted)
	{
		return 0;
	}
	//init mtd
	// NAND.nand_init(0)
	result = initDriver();

	if(result)
	{
		return result;
	}

	mtd = get_nand_dev_by_index(0);


	//init ahmifs
	//read sb
	result = readSuperBlock(this, &(this->config));
	rt_kprintf("read SuperBlock value:\n");
	uint8_t* ptemp = (uint8_t*)&(this->config);
	for(uint32_t i = 0; i < sizeof(SuperBlock); i++)
	{
	    rt_kprintf("%02x ", ptemp[i]);
	}
	rt_kprintf("\n");
	if(result)
	{
		return result;
	}
	if(!isValidAHMIFSElement(this->config)){
		return -EAHMIFSMAGIC;
	}

	//init workBuf
	workBuf = (u8*)ahmifsMalloc(LogicChunkSize);
	rt_kprintf("16KB workBuf address:0x%08x.\n", (uint32_t)workBuf);

	//calculate data start addr, data block num
	u16 dataBlockNum = this->config.blockNum;
	dataBlockNum -= this->config.tempBlockNum;

	for(int i=0;i<this->config.partitions;i++){
		PartitionTableEntry* partitionTableEntry = this->config.partitionTable + i;
		dataBlockNum -= (partitionTableEntry->lookupTableBlocks + partitionTableEntry->indexBlocks + 1);
	}
	this->config.dataBlockNum = dataBlockNum;
	rt_kprintf("dataBlockNum:0x%08x.\n", this->config.dataBlockNum);

	this->config.dataStartAddr = this->config.partitionTable[this->config.partitions-1].indexAddr + this->config.blockSize * this->config.partitionTable[this->config.partitions-1].indexBlocks;
	rt_kprintf("lookupTableAddr:0x%08x.\n", this->config.partitionTable[this->config.partitions-1].lookupTableAddr);
	rt_kprintf("indexAddr:0x%08x.\n", this->config.partitionTable[this->config.partitions-1].indexAddr);
	rt_kprintf("blockSize:0x%08x.\n", this->config.blockSize);
	rt_kprintf("indexBlocks:0x%08x.\n", this->config.partitionTable[this->config.partitions-1].indexBlocks);
	rt_kprintf("dataStartAddr:0x%08x.\n", *(uint32_t *)(&this->config.dataStartAddr));

	//check temp
	result = checkTempBlockPointer(this);
	rt_kprintf("checkTempBlockPointer result:0x%08x.\n", result);
	if(result)
	{
		return result;
	}

	//cache index
	for(int i=0;i<this->config.partitions;i++)
	{
		PartitionTableEntry* partitionTableEntry = this->config.partitionTable + i;
	    result = readIndexsFromFlash(this, partitionTableEntry->partitionName, partitionTableEntry->indexAddr, partitionTableEntry->indexBlocks, this->indexCache + i);
	    if(result)
	    {
	    	return result;
	    }
	    result = restoreFromCrash(this, partitionTableEntry->partitionName);
	    if(result)
	    {
	    	return result;
	    }
	}

	rt_kprintf("after read Indexs.\n");

	//init physical block status list
//	for(int i=0;i<this->config.dataBlockNum;i++){
//		this.blockStatusList.push(new BlockStatus())
//	}

	//待确认???
	blockStatusList = (BlockStatus*)ahmifsMalloc(this->config.dataBlockNum * sizeof(BlockStatus));

	memset(blockStatusList, 0, this->config.dataBlockNum * sizeof(BlockStatus));

//	tempIndex.physicalAddr = this->config.sbOffset;
//	tempIndex.csize = this->config.dataStartAddr - this->config.sbOffset;
//	setBlockStatus(this, &tempIndex);

	Index* index = NULL;
	for(int i=0;i<this->config.partitions;i++)
	{
		PartitionTableEntry* partitionTableEntry = this->config.partitionTable + i;
		IndexCache* curIndexCache = getIndexCacheByDisk(this->indexCache, partitionTableEntry->partitionName);

		rt_kprintf("curIndexCache->normalNum:0x%08x.\n", curIndexCache->normalNum);
		for(int j=0;j<curIndexCache->normalNum;j++)
		{
			index = curIndexCache->normal + j;
			setBlockStatus(this, index);
		}

		rt_kprintf("curIndexCache->journalNum:0x%08x.\n", curIndexCache->journalNum);
		for(int j=0;j<curIndexCache->journalNum;j++)
		{
			index = curIndexCache->journal + j;
			setBlockStatus(this, index);
		}
	}

	rt_kprintf("after setBlockStatus.\n");

	this->mounted = 1;
	return 0;
}

/**
 * unmount - unmount disk
 * @return int: execution result
 * currently just mark mounted 0
 *
 */
int AHMIFS::unmount()
{
	this->mounted = 0;
	return 0;
}

/**
 * readFromFlash - read from flash
 * @param u64: offset
 * @param u32: size of bytes to read
 * @param u8*: buf to receive data
 * @return int: execution result
 *
 */
int AHMIFS::readFromFlash(u64 offset, u32 size, u8* buf)
{
	//u32 retLen = 0;
	int result = 0;

	result = ahmifs_flash_read(offset, size, buf);
	//result = mtd_read(this->mtd, offset, size, &retLen, buf);
	if(result)
	{
		return result;
	}
	//if(retLen != size)
	//{
	//	return -EIO;
	//}
	return 0;
}

/**
 * writeToFlash - write to flash
 * @param u64: offset
 * @param u32: size of bytes to read
 * @param u8*: buf to receive data
 * @return int: execution result
 *
 */
int AHMIFS::writeToFlash(u64 offset, u32 size, u8* buf)
{
	//u32 retLen = 0;
	int result = 0;

	uint32_t i = 0, addr_temp;
	uint8_t *buffer_temp;

	ahmifs_flash_clrWriteProtect();

	for(i = 0; i < size/4; i++)
	{
		addr_temp = offset + 4*i;
		buffer_temp = buf + 4*i;
		/*result =*/ ahmifs_flash_write(addr_temp, 4, buffer_temp);
	}
	//result = ext_flash_write(offset, size, buf);
	ahmifs_flash_setWriteProtect();
	//result = mtd_write(this->mtd, offset, size, &retLen, buf);
	if(result)
	{
		return result;
	}
	//if(retLen != size)
	//{
	//	return -EIO;
	//}
	return 0;
}

/**
 * eraseFlash - erase flash
 * @param u64: offset
 * @param u32: size of bytes to erase
 * @return int: execution result
 *
 * erase flash from offset, size should be multiple of mtd erasesize
 *
 */
int AHMIFS::eraseFlash(u64 offset, u32 size)
{
	if(size % this->config.blockSize)
	{
		//should be multiple of mtd erasesize
		return -EINVAL;
	}
	struct erase_info eraseInfo = erase_info();
	eraseInfo.addr = offset;
	eraseInfo.len = size;
	int result = 0;
	ahmifs_flash_clrWriteProtect();
	for(int i = 0; i < (size / this->config.blockSize); i++)
	{
	    ahmifs_flash_erase(offset + i * this->config.blockSize);
//		result = ahmifs_flash_erase(offset + i * this->config.blockSize);
//		if(result){
//			ahmifs_flash_setWriteProtect();
//			return result;
//		}
	}
	ahmifs_flash_setWriteProtect();
	//int result = mtd_erase(this->mtd,&eraseInfo);
	if(result){
		return result;
	}
	return 0;
}


/**
 * allocateFreeLogicSpace - allocate free logic space
 * @param char: partition name
 * @param u32: size of bytes to allocate
 * @param u64*: addr ptr
 * @return int: execution result
 *
 * allocate serial free logic space, set addr if success
 *
 */
int AHMIFS::allocateFreeLogicSpace(char partitionName, u32 size, u64* addr)
{
	//allocate serial 16KB space
	IndexCache* curIndexCache = getIndexCacheByDisk(this->indexCache, partitionName);
	Index* commitedIndexCache[MaxFileNum + MaxJournalNum];
	u64 startAddr = 0;

	for(int i=0;i<curIndexCache->normalNum;i++)
	{
		commitedIndexCache[i] = curIndexCache->normal + i;
	}
	for(int i=0;i<curIndexCache->journalNum;i++)
	{
		commitedIndexCache[i+curIndexCache->normalNum] = curIndexCache->journal + i;
	}

	sortByLogicAddr(commitedIndexCache, curIndexCache->normalNum + curIndexCache->journalNum);

	for(int j=0;j<curIndexCache->normalNum + curIndexCache->journalNum;j++)
	{
		Index* index = commitedIndexCache[j];

		if(startAddr + size < index->logicAddr)
		{
			*addr = startAddr;
		}
		else
		{
			startAddr = max_t(u64,startAddr, index->logicAddr + index->size);
		}

	}

	if(startAddr + size < MaxLogicSpaceSize)
	{
		*addr = startAddr;
	}
	else
	{
		return -ENOMEM;
	}
	return 0;
}


/**
 * allocateFreePhysicalSpace - allocate free physical space
 * @param u32: size of bytes to allocate
 * @param u64*: addr ptr
 * @return int: execution result
 *
 * allocate serial free physical space, set addr if success
 *
 */
int AHMIFS::allocateFreePhysicalSpace(u32 size, u64* addr)
{
	if(size == 0)
		return -EAGAIN;

	u16 pages = (size + this->config.pageSize - 1) / this->config.pageSize;
	u16 pagesPerBlock = this->config.blockSize/ this->config.pageSize;
	u16 blockID = 0;
	u16 pageID = 0;
	u16 pagesLeft = pages;
	u8 curPageDirty = 0;
	for(int i=0;i<this->config.dataBlockNum;i++){
		u8* pageDirtyList = this->blockStatusList[i].pageDirtyList;
		for(int j=0;j<pagesPerBlock;j++){
			curPageDirty = pageDirtyList[j/8] & (1<<(j%8));
			if(curPageDirty){
				pagesLeft = pages;
				blockID = i;
				pageID = j+1;
			}else{
				pagesLeft--;
				if(pagesLeft == 0){
					//finish
					*addr =  /*this->config.dataStartAddr +*/ blockID * this->config.blockSize +  pageID * this->config.pageSize;
					rt_kprintf("allocateFreePhysicalSpace blockID: %02x, pageID: %02x, address:%08x.\n", blockID, pageID, *(uint32_t *)addr);
					return 0;
				}
			}
		}
	}
	return -ENOMEM;
}


/**
 * deallocateSpace - deallocate space
 * @param Sequence*: sequence list to deallocate
 * @param u8: size sequence list
 * @param u8: whether is data block
 * @return int: execution result
 *
 * deallocate physical space with sequences, clear block status if is data block
 *
 */
int AHMIFS::deallocateSpace(char disk, Sequence* eraseSequence, u8 sequenceSize, u8 isData)
{
	int result  = 0;
	long long blockStartAddr = -1;
	long long curAddr = -1;
	u64 tempBlockAddr = (this->config.blockNum - this->config.tempBlockNum + this->tempBlockPointer)*this->config.blockSize;
	Sequence* curEraseRange;
	for(int i=0;i<sequenceSize;i++){
		curEraseRange = eraseSequence + i;
		if(blockStartAddr == -1){
			blockStartAddr = curEraseRange->values[0] / this->config.blockSize * this->config.blockSize;
			curAddr = blockStartAddr;
		}
		if(curAddr < curEraseRange->values[0]){
			//copy
			result = copyBlockUsefulData(this, curAddr, curEraseRange->values[0] - curAddr, tempBlockAddr + curAddr - blockStartAddr);
			if(result)
			{
				return result;
			}
		}
		curAddr = max_t(long long, curEraseRange->values[1], curAddr);
	}
	if(curAddr != -1){
		long long blockEndAddr = (curEraseRange->values[0] / this->config.blockSize + 1) * this->config.blockSize;
		if(curAddr < blockEndAddr){
			//copy
			result = copyBlockUsefulData(this, curAddr, blockEndAddr - curAddr, tempBlockAddr + curAddr - blockStartAddr);
			if(result)
			{
				return result;
			}
		}
		//finish copy block to temp block
		result = this->writeGCJournal(disk, savedBlock, blockEndAddr, 0);
		if(result)
		{
			return result;
		}
		//
		//erase block

		int result = this->eraseFlash(blockStartAddr, this->config.blockSize);
		if(result)
		{
			return result;
		}

		//finish erase block
		result = this->writeGCJournal(disk, erasedBlock, blockEndAddr, 0);
		if(result)
		{
			return result;
		}

		result = copyBlockUsefulData(this, tempBlockAddr, this->config.blockSize, blockStartAddr);
		if(result)
		{
			return result;
		}

		//finish copy block back
		result = this->writeGCJournal(disk, restoredBlock, blockEndAddr, 0);
		if(result)
		{
			return result;
		}

		if(isData){
			//update blockStatus
			for(int i=0;i<sequenceSize;i++){
				curEraseRange = eraseSequence + i;
				clearDataBlockStatus(this, curEraseRange->values[0]-this->config.dataStartAddr, curEraseRange->values[1]-curEraseRange->values[0]);
			}
		}

		if(this->tempBlockPointer+1 == this->config.tempBlockNum){
			resetTempBlock(this);
		}else{
			this->tempBlockPointer+=1;
		}
	}
	return 0;
}


/**
 * compressChunk - compress a chunk data
 * @param u8*: in buffer
 * @param u16: in buffer size
 * @param u8*: out buffer
 * @param u16*: out buffer size ptr
 * @return int: execution result
 *
 * compress in buffer to out buffer, update outSize
 *
 */
int AHMIFS::compressChunk(u8*inBuffer, u16 inBufferSize, u8* outBuffer, u16* outSize)
{
	u16 temp = 0;

	temp = compress_test(outBuffer, inBuffer);
	//TODO
	//just copy
	//for(int i=0;i<inBufferSize;i++)
	//{
	//	outBuffer[i] = inBuffer[i];
	//}
	//*outSize = inBufferSize;
	*outSize = temp;
	return 0;
}

/**
 * decompressChunk - decompress data
 * @param u8*: in buffer
 * @param u16: in buffer size
 * @param u8*: out buffer
 * @param u16*: out buffer size ptr
 * @return int: execution result
 *
 * decompress in buffer to out buffer, update outSize
 *
 */
int AHMIFS::decompressChunk(u8*inBuffer, u16 inBufferSize, u8* outBuffer, u16* outSize)
{
	decompress_test(outBuffer, inBuffer, inBufferSize);
	//TODO
	//just copy
	//for(int i=0;i<inBufferSize;i++)
	//{
	//	outBuffer[i] = inBuffer[i];
	//}
	//*outSize = inBufferSize;
	*outSize = LogicChunkSize;
	return 0;
}

/**
 * writeJournal - write a journal index to flash
 * @param char: disk
 * @param Index: journal index to write
 * @return int: execution result
 *
 * write a journal index to flash, if journal reach the end, flush journals
 *
 */
int AHMIFS::writeJournal(char disk, Index index)
{
	IndexCache* curIndexCache = getIndexCacheByDisk(this->indexCache, disk);
	//calculate version
	//todo
	int result = 0;
	curIndexCache->journal[curIndexCache->journalNum] = index;
	curIndexCache->journalNum++;
	//write journal to flash, one page per journal
	PartitionTableEntry* partitionTableEntry =  getPartitionTableEntry(this, disk);
	//last index block is journal block
	u64 journalStartAddr = partitionTableEntry->indexAddr + this->config.blockSize * (partitionTableEntry->indexBlocks-1);
	u64 offset = (curIndexCache->journalNum-1) * this->config.pageSize;

	result = this->writeToFlash(journalStartAddr + offset, sizeof(index), (u8*)(&index));
	if(result)
	{
		return result;
	}

	if(curIndexCache->journalNum == this->config.blockSize/this->config.pageSize)
	{
		//flush journals
		result = flushJournals(this, disk);
		return result;
	}

	return 0;
}


int AHMIFS::writeGCJournal(char disk, u8 type, u64 arg1, u64 arg2)
{
	IndexCache* curIndexCache = getIndexCacheByDisk(this->indexCache, disk);
	PartitionTableEntry* partitionTableEntry =  getPartitionTableEntry(this, disk);
	//calculate version
	//todo
	int result = 0;
	int gcJournalsPerPage = (this->config.pageSize - sizeof(Index))/sizeof(GCJournal);

	GCJournal curJournal;
	curJournal.magic = AHMIFS_MAGIC;
	curJournal.type = type;
	curJournal.arg1 = arg1;
	curJournal.arg2 = arg2;
	curIndexCache->gcJournals[curIndexCache->gcJournalNum] = curJournal;
	curIndexCache->gcJournalNum++;
	if(curIndexCache->gcJournalNum > MaxGCJournalNum)
	{
		return -EAHMIFSMAXGCJOURNAL;
	}
	u64 offset = curIndexCache->gcJournalNum / gcJournalsPerPage * this->config.pageSize + sizeof(Index) + (curIndexCache->gcJournalNum % gcJournalsPerPage) * sizeof(GCJournal);

	if(offset >= partitionTableEntry->indexAddr + this->config.blockSize * (partitionTableEntry->indexBlocks))
	{
		return -ENOMEM;
	}

	result = this->writeToFlash(offset, sizeof(GCJournal), (u8*)(&curJournal));
	return result;


}


/**
 * gc - garbage collection
 * @param u8: level
 * @return int: execution result
 *
 * execute garbage collection, if level is 0/1, flush journals,
 * otherwise rearrange holes after flushing journals
 *
 */
int AHMIFS::gc(u8 level=0)
{
	//level: 0, 1, flush journals
	//level: 2, flush journals and rearrange holes

	//flush journals
	for(int i=0;i<this->config.partitions;i++)
	{
		PartitionTableEntry* partitionTableEntry = &(this->config.partitionTable[i]);
		char disk = partitionTableEntry->partitionName;
		int result = flushJournals(this, disk);
		if(result)
		{
			return result;
		}
	}
	if(level > 1)
	{
		//rearrange

	}

	return 0;
}


//user space

/**
 * create - create a file
 * @param char*: file path name
 * @param u8: whether compress
 * @param u32: size of file to allocate
 * @return int: file hanlde, < 0 means error
 *
 * allocate logic and physical space for new file,
 * return file handle if success, otherwise return error
 *
 */
int AHMIFS::create(char* name, u8 compress, u32 size)
{
    u64 logicAddr;
    u64 physicalAddr;
    FileHandleData fileHandleData;
    Index* index;
	int result = 0;
	char* fileName;
	char disk;


	result = getFilePath(name, &disk, &fileName);
	if(result)
	{
		return result;
	}

	rt_kprintf("disk: %c.\n", disk);
	rt_kprintf("fileName: %s.\n", fileName);

	result = this->allocateFreeLogicSpace(disk, size, &logicAddr);
	rt_kprintf("allocateFreeLogicSpace: 0x%08x.\n", logicAddr);

	if(result)
	{
		return result;
	}

	result = this->allocateFreePhysicalSpace(size, &physicalAddr);

	if(result)
	{
		return result;
	}

	ahmifs_memset(&fileHandleData, 0, sizeof(FileHandleData));

	index = &(fileHandleData.index);
	index->magic = AHMIFS_MAGIC;

	copyToIndexName(index->name, fileName);

	index->hash = nameToHash((u8*)(index->name));
	index->mode = compress ? 1 : 0;
	index->size = size;
	index->csize = size;
	index->logicAddr = logicAddr;
	index->physicalAddr = physicalAddr;
	rt_kprintf("allocateFreePhysicalSpace: 0x%08x.\n", *(uint32_t*)(&physicalAddr));
	rt_kprintf("index->physicalAddr: 0x%08x.\n", index->physicalAddr);

	//fileHandleData.index = index;
	fileHandleData.type = WRITE;
	fileHandleData.disk = disk;

	int handle = addToFileHandleList(this, &fileHandleData);
	rt_kprintf("this->fileHandlerList[0].index.physicalAddr: 0x%08x.\n", this->fileHandlerList[0].index.physicalAddr);
	rt_kprintf("allocate handle: 0x%08x.\n", handle);
	return handle;

}


/**
 * open - open a file, read only
 * @param char*: file path name
 * @return int: file hanlde, < 0 means error
 *
 * open a file with path name,
 * return file handle if success, otherwise return error
 *
 */
int AHMIFS::open(char* name)
{
	int result = 0;
	char disk;
	char* fileName;
	result = getFilePath(name, &disk, &fileName);
	if(result)
	{
		return result;
	}

	//check exists
	Index* index = NULL;
	result = getCacheIndex(this, disk, fileName, &index);
	if(result)
	{
		return result;
	}

	if(index){
		if(index->journalType != DELETE){
			//exist
			FileHandleData fileHandleData;
			fileHandleData.index = *index;
			fileHandleData.type = READ;
			fileHandleData.disk = disk;
			fileHandleData.filePointer = 0;
			fileHandleData.filePhysicalPointer = 0;
			int handle = addToFileHandleList(this, &fileHandleData);
			return handle;
		}
	}

	return -ENOENT;
}


/**
 * close - close a file
 * @param u8: file handle
 * @return int: execution result
 *
 * close a file with file handle
 *
 */
int AHMIFS::close(u8 fileDescriptionHandle)
{
	if(fileDescriptionHandle >=0 && fileDescriptionHandle < MaxFileHandleNum)
	{
		//write
		//save to journal
		if(this->fileHandlerList[fileDescriptionHandle].type == WRITE && !isEOF(this->fileHandlerList[fileDescriptionHandle]))
		{
			FileHandleData* fileHandleData= this->fileHandlerList + fileDescriptionHandle;

			fileHandleData->index.journalType = CREATE;
//			//update block status
//			markDataBlockStatus(this, fileHandleData->index.physicalAddr, fileHandleData->index.csize);
			int result = this->writeJournal(fileHandleData->disk, fileHandleData->index);
			if(result)
			{
				return result;
			}
		}
		this->fileHandlerList[fileDescriptionHandle].status = 0;
		this->fileHandlerList[fileDescriptionHandle].index.physicalAddr = 0;
		return 0;
	}
	else
	{
		return -EAHMIFSBADHANDLE;
	}

}


/**
 * read - read file data to buffer
 * @param u8: file handle
 * @param u32: size of bytes to read
 * @param u32*: size of bytes read
 * @param u8*: buffer to receive data
 * @return int: execution result
 *
 * read file size bytes by file handle to buffer, update retLen
 *
 */
int AHMIFS::read(u8 fileDescriptionHandle, u32 size, u32 *retLen, u8* buffer)
{
	int result = 0;
	*retLen = 0;
	if(fileDescriptionHandle >= MaxFileHandleNum)
	{
		return -EAHMIFSBADHANDLE;
	}
	FileHandleData * fileHandleData =  this->fileHandlerList + fileDescriptionHandle;
	if(fileHandleData->status == 0)
	{
		return -EAHMIFSBADHANDLE;
	}


	if(fileHandleData->type != READ){
		return -EAHMIFSBADHANDLE;
	}

//	if(size % LogicChunkSize)
//	{
//		//size should be multiple of 16KB
//		return -EINVAL;
//	}

	u64 logicStartAddr = fileHandleData->index.logicAddr;
	if(logicStartAddr % LogicChunkSize)
	{
		//logic addr should be multiple of 16KB
		return -EINVAL;
	}
	u64 curLogicAddr = 0;

	char disk = fileHandleData->disk;
	for(u32 i=0;i<size;i+=LogicChunkSize)
	{
		curLogicAddr = logicStartAddr + fileHandleData->filePointer;
		result = readSingleLookupTableEntryData(this, disk, curLogicAddr, buffer);
		if(result)
		{
			return result;
		}
		fileHandleData->filePointer += LogicChunkSize;
		*retLen += LogicChunkSize;
		buffer += LogicChunkSize;
		if(isEOF((*fileHandleData)))
		{
			return 0;
		}
	}
	return 0;
}


/**
 * write - write data to file
 * @param u8: file handle
 * @param u32: size of bytes to write
 * @param u32*: size of bytes wrote
 * @param u8*: buffer of data
 * @return int: execution result
 *
 * write size bytes of buffer to file, update retLen
 *
 */
int AHMIFS::write(u8 fileDescriptionHandle, u32 size, u32 *retLen, u8* buffer)
{
    u64 logicStartAddr;
    u64 curLogicAddr;
    u64 physicalStartAddr;
    u64 curPhysicalAddr;
    u32 curRetLen;
	int result;
	char disk;

	*retLen = 0;

	if(fileDescriptionHandle >= MaxFileHandleNum)
	{
		return -EAHMIFSBADHANDLE;
	}
	FileHandleData * fileHandleData =  this->fileHandlerList + fileDescriptionHandle;

	if(fileHandleData->status == 0)
	{
		return -EAHMIFSBADHANDLE;
	}

	if(fileHandleData->type != WRITE)
	{
		return -EAHMIFSBADHANDLE;
	}

//	if(size % LogicChunkSize)
//	{
//		//size should be multiple of 16KB
//		return -EINVAL;
//	}

	logicStartAddr = fileHandleData->index.logicAddr;
	curLogicAddr = 0;

	rt_kprintf("fileHandleData->index.logicAddr: 0x%08x.\n", fileHandleData->index.logicAddr);

	physicalStartAddr = fileHandleData->index.physicalAddr;
	curPhysicalAddr = 0;

	rt_kprintf("fileHandleData->index.physicalAddr: 0x%08x.\n", fileHandleData->index.physicalAddr);

	disk = fileHandleData->disk;

	for(u32 i=0;i<size;i+=LogicChunkSize)
	{
		curLogicAddr = logicStartAddr + fileHandleData->filePointer;
		curPhysicalAddr = physicalStartAddr + fileHandleData->filePhysicalPointer;


		result = writeSingleLookupTableEntryData(this, disk, curLogicAddr, curPhysicalAddr, buffer, fileHandleData->index.mode & 1,&curRetLen);
		if(result)
		{
			return result;
		}
		fileHandleData->filePointer += LogicChunkSize;
		fileHandleData->filePhysicalPointer += curRetLen;
		*retLen += curRetLen;
		buffer += curRetLen;

		fileHandleData->index.csize = *retLen;

//		rt_kprintf("before markDataBlockStatus fileHandleData->filePhysicalPointer:0x%08x, curRetLen: 0x%08x.\n", fileHandleData->filePhysicalPointer, curRetLen);
		//update block status
		markDataBlockStatus(this, fileHandleData->index.physicalAddr+ fileHandleData->filePhysicalPointer - curRetLen, curRetLen);
		// if eof, wirte journal
		if(isEOF((*fileHandleData)))
		{

			fileHandleData->index.journalType = CREATE;
//			//update block status
//			markDataBlockStatus(this, fileHandleData->index.physicalAddr, fileHandleData->index.csize);
			result = this->writeJournal(disk, fileHandleData->index);
			if(result)
			{
				return result;
			}
		}
	}


	return 0;
}


/**
 * seek - seek file pointer with offset
 * @param u8: file handle
 * @param u64: offset to seek
 * @return int: execution result
 *
 * set file logic pointer with offset,
 * find logic pointer corresponding physical addr,
 * set physical pointer
 *
 */
int AHMIFS::seek(u8 fileDescriptionHandle, u64 offset)
{
	int result = 0;
	if(fileDescriptionHandle >= MaxFileHandleNum)
	{
		return -EAHMIFSBADHANDLE;
	}
	FileHandleData * fileHandleData =  this->fileHandlerList + fileDescriptionHandle;

	if(fileHandleData->status == 0)
	{
		return -EAHMIFSBADHANDLE;
	}

//	if(offset % LogicChunkSize)
//	{
//		//size should be multiple of 16KB
//		return -EINVAL;
//	}

	if(offset < 0)
	{
		return -EINVAL;
	}
	if(offset >= fileHandleData->index.size)
	{
		return -EINVAL;
	}
	if(fileHandleData->type != READ)
	{
		//only support read seek
		return -EINVAL;
	}


	//seek physical addr
	PartitionTableEntry* partitionTableEntry = getPartitionTableEntry(this, fileHandleData->disk);
	if(!partitionTableEntry)
	{
		return -EIO;
	}

	u64 lookupTableAddr = partitionTableEntry->lookupTableAddr;

	LookupTableEntry lookupTableEntry;

	result = readSingleLookupTableEntry(this, lookupTableAddr, fileHandleData->index.logicAddr + offset, (u8*)(&lookupTableEntry));
	if(result)
	{
		return result;
	}

	fileHandleData->filePointer = offset;
	fileHandleData->filePhysicalPointer = getPhysicalAddr(lookupTableEntry);
	return 0;

}


/**
 * stat - get file index
 * @param char*: path name
 * @param Index*: index ptr
 * @return int: execution result
 *
 * find file index by full path, if found, update index, otherwise return error
 *
 */
int AHMIFS::stat(char* name, Index* index)
{
	int result = 0;
	char disk;
	char* fileName;
	result = getFilePath(name, &disk, &fileName);
	if(result)
	{
		return result;
	}

	//check exists
	result = getCacheIndex(this, disk, fileName, &index);
	if(result)
	{
		return result;
	}

	if(index && index->journalType != DELETE)
	{
		return 0;
	}
	else
	{
		index = NULL;
	}
	return -ENOENT;
}


/**
 * unlink - remove file
 * @param char*: path name
 * @return int: execution result
 *
 * remove file by path, add a delete journal
 *
 */
int AHMIFS::unlink(char*name)
{
	//check exists
	int result = 0;
	char disk;
	char* fileName;
	result = getFilePath(name, &disk, &fileName);
	if(result)
	{
		return result;
	}
	Index* srcIndex;
	result = getCacheIndex(this, disk, fileName, &srcIndex);
	if(result)
	{
		return result;
	}

	if(srcIndex && srcIndex->journalType != DELETE)
	{
		Index index;
		index = *srcIndex;
		index.journalType = DELETE;
		result = this->writeJournal(disk, index);
		return result;
	}
	else
	{
		return -ENOENT;
	}
}

/**
 * rename - rename file
 * @param char*: path name
 * @param char*: new path name
 * @return int: execution result
 *
 * rename a file with new path name, add a rename journal
 *
 */
int AHMIFS::rename(char* name, char* newName)
{
	if(!newName)
	{
		return -EINVAL;
	}
	//check exists
	int result = 0;
	char disk;
	char* fileName;
	result = getFilePath(name, &disk, &fileName);
	if(result)
	{
		return result;
	}
	Index* srcIndex;
	result = getCacheIndex(this, disk, fileName, &srcIndex);
	if(result)
	{
		return result;
	}
	if(srcIndex && srcIndex->journalType != DELETE)
	{
		char newDisk;
		char* newFileName;
		result = getFilePath(name, &newDisk, &newFileName);
		if(result)
		{
			return result;
		}

		if(newDisk != disk){
			//should at the same disk
			return -EINVAL;
		}

		Index index = *srcIndex;
		index.journalType = RENAME;
		copyToIndexName(index.name, newFileName);
		index.oldHash = index.hash;
		index.hash = nameToHash((u8*)(index.name));
		result = this->writeJournal(disk, index);
		return result;
	}
	else
	{
		return -ENOENT;
	}
}
