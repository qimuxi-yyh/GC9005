/*
 * ahmifs.h
 *
 *  Created on: 2022年3月21日
 *      Author: zeyuc
 */

#ifndef COMMONSOURCE_AHMI_AHMIFS_AHMIFS_H_
#define COMMONSOURCE_AHMI_AHMIFS_AHMIFS_H_

#include "errorcodes.h"

#include "ahmifsType.h"

#include "mtd.h"

#define AHMIFS_MAGIC  0x5F55FF5F

#define MaxPartitionNum  1

#define MaxFileHandleNum 2

#define MaxFileNum 256

#define MaxJournalNum 64

#define MaxGCJournalNum 256

#define MaxPageInBlock 64

#define MaxLogicSpaceSize (2<<20)

#define LogicChunkSize (16*1024)  //16KB

#define SuperBlockStartAddr 	(3*1024*1024)//50MB

typedef enum
{
	CREATE = 0,
	DELETE,
	RENAME
}JournalTypes;

typedef enum
{
	savedBlock = 0,
	erasedBlock,
	restoredBlock,
	willDeallocateAllSpace,
	deallocatedAllSpace,
	savedIndexBlock,
	erasedIndexBlock,
	restoredIndexBlock

}GCJournalTypes;

typedef enum
{
	READ = 0,
	WRITE
}FileOperationTypes;

/**
 * PartitionTableEntry - structure of Partition Table Entry
 * @partitionName:char - partition name
 * @lookupTableAddr:u32 - lookup table start addr of this partition
 * @lookupTableBlocks:u8 - lookup table blocks of this partition
 * @indexAddr:u32 - index start addr of this partition
 * @indexBlocks:u8 - index blocks of this partition
 *
 */
typedef struct {
	char partitionName;
	u32 lookupTableAddr;
	u8 lookupTableBlocks;
	u32 indexAddr;
	u8 indexBlocks;
}PartitionTableEntry;


/**
 * SuperBlock - structure of Super Block
 * @magic:u32 - magic number of file system
 * @sbOffset:u64 - super block offset of disk
 * @blockSize:u32 - block size
 * @pageSize:u16 - page size
 * @blockNum:u16 - total block num of file system
 * @tempBlockNum:u8 - temp block num
 * @partitions:u8 - partitions of file system
 * @dataBlockNum:u16 - data block num
 * @dataStartAddr:u64 - data block start addr
 * @partitionTable:PartitionTableEntry[] - partition tables
 */
typedef struct {
	u32 magic;
	u64 sbOffset;
	u32 blockSize;
	u16 pageSize;
	u16 blockNum;
	u8 tempBlockNum;
	u8 partitions;

	u16 dataBlockNum;
	u64 dataStartAddr;

	PartitionTableEntry partitionTable[MaxPartitionNum];

}SuperBlock;

#define isValidAHMIFSElement(x) (x.magic == AHMIFS_MAGIC)


/**
 * LookupTableEntry - structure of Lookup Table Entry
 * @compressedSize:u8 - compressed size, KB
 * @mode:u8 - 0:3 compress, 4:7 physical addr high
 * @addr_low:u16 - physical addr low
 */
typedef struct {
	u8 compressedSize;
	u8 mode;
	u16 addr_low;
}LookupTableEntry;

#define getPhysicalAddr(x) (((x.mode >> 4) << 16) | x.addr_low)

/**
 * Index - structure of Index
 * @magic:u32 - magic number of file system
 * @hash:u32 - hash of index name
 * @size:u32 - logic size
 * @csize:u32 - physical size
 * @logicAddr:u32 - logic addr
 * @physicalAddr:u32 - physical addr
 * @oldHash:u32 - old hash for old name
 * @name:char[32] - index name
 * @mode:u8 - file mode bit0: 1 compress 0 no compress
 * @journalType:u8 - journal type
 * @reserved:u8[2]
 */
typedef struct{
	u32 magic;

	u32 hash;

	u32 size;
	u32 csize;
	u32 logicAddr;
	u32 physicalAddr;
	u32 oldHash;
	char name[32];
	u8 mode;
	u8 journalType;
	u8 reserved[2];
}Index;


/**
 * GCJournal - structure of GCJournal
 * @magic:u32 - magic number of file system
 * @arg1:u32 - argument 1
 * @arg2:u32 - argument 2
 * @type:u8 - type of this GCJournal
 * @reserved:u8[3]
 */
typedef struct{
	u32 magic;

	u32 arg1;
	u32 arg2;
	u8 type;
	u8 reserved[3];
}GCJournal;


/**
 * BlockStatus - structure of Block Status
 * @isBad:u8 - block is bad
 * @pageDirtyList:u8[] - page dirty bits
 * @dirtyPageNum:u8 - num of dirty page
 */
typedef struct{
	u8 isBad;
	u8 pageDirtyList[MaxPageInBlock/8];
    u8 dirtyPageNum;
}BlockStatus;


/**
 * FileHandleData - structure of FileHandle Data
 * @disk:char - partition name
 * @index:Index - file hanlde related index
 * @filePointer:u32 - file logic addr pointer
 * @filePhysicalPointer:u32 - file physical addr pointer
 * @type:FileOperationType - file operation type
 * @status:u8 - file handle data status, 1:valid 0:invalid
 */
typedef struct{
	char disk;
	Index index;
	u32 filePointer;
	u32 filePhysicalPointer;
	FileOperationTypes type;
	u8 status;//0: blank
}FileHandleData;

#define isEOF(x) (x.filePointer >= x.index.size)

/**
 * IndexCache - structure of Index Cache
 * @partitionName:char - partition name
 * @normal:Index[] - normal index list
 * @journal:Index[] - journal index list
 * @normalNum:u8 - normal index num
 * @journalNum:u8 - journal index num
 */
typedef struct{
	char partitionName;
	Index normal[MaxFileNum];
	Index journal[MaxJournalNum];
	u8 normalNum;
	u8 journalNum;
	GCJournal gcJournals[MaxGCJournalNum];
	u8 gcJournalNum;
}IndexCache;

typedef struct{
	u64 values[2];
}Sequence;


/**
 * AHMIFS - structure of AHMI File System
 * @config:SuperBlock - config of AHMIFS
 * @fileHandlerList:FileHandleData[] - file handles to reference files
 * @blockStatusList:BlockStatus* - list to record dirty block pages
 * @indexCache:IndexCache[] - index cache of all file indexes
 * @workBuf:u8* - temp buf for inner usage
 * @tempBlockPointer:u32 - pointer to current clean temp block
 * @mtd:mtd_info* - AHMIFS related mtd
 * @mounted:u8 - whether disk mounted
 *
 */
class AHMIFS {
public:
	//variables
	SuperBlock config;
	FileHandleData fileHandlerList[MaxFileHandleNum];
	BlockStatus* blockStatusList;

	IndexCache indexCache[MaxPartitionNum];

	u8* workBuf;


	u32 tempBlockPointer;

	struct mtd_info* mtd;

	u8 mounted;

	//system space
	int format(SuperBlock *config);

	int mount();

	int unmount();

	int allocateFreeLogicSpace(char partitionName, u32 size, u64* addr);

	int allocateFreePhysicalSpace(u32 size, u64* addr);

	int deallocateSpace(char disk, Sequence* eraseSequence, u8 sequenceSize, u8 isData);

	int readFromFlash(u64 offset, u32 size, u8* buf);

	int writeToFlash(u64 offset, u32 size, u8* buf);

	int eraseFlash(u64 offset, u32 size);

	int compressChunk(u8*inBuffer, u16 inBufferSize, u8* outBuffer, u16* outSize);

	int decompressChunk(u8*inBuffer, u16 inBufferSize, u8* outBuffer, u16* outSize);

	int writeJournal(char disk, Index index);

	int writeGCJournal(char disk, u8 type, u64 arg1, u64 arg2);

	int gc(u8 level);


	//user space
	int create(char* name, u8 compress, u32 size);

	int open(char* name);

	int close(u8 fileDescriptionHandle);

	int read(u8 fileDescriptionHandle, u32 size, u32 *retLen, u8* buffer);

	int write(u8 fileDescriptionHandle, u32 size, u32 *retLen, u8* buffer);

	int seek(u8 fileDescriptionHandle, u64 offset);

	int stat(char* name, Index* index);

	int unlink(char*name);

	int rename(char* name, char* newName);



	AHMIFS();
	virtual ~AHMIFS();
};

int compress_test(uint8_t* outBuffer, uint8_t* FilePtr);
void decompress_test(uint8_t* outBuffer, uint8_t* FilePtr, uint16_t FileSize);

#endif /* COMMONSOURCE_AHMI_AHMIFS_AHMIFS_H_ */
