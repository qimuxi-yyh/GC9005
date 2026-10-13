/*
 * mtd.h
 *
 *  Created on: 2022年3月14日
 *      Author: zeyuc
 */

#ifndef COMMONSOURCE_AHMI_AHMIFS_MTD_H_
#define COMMONSOURCE_AHMI_AHMIFS_MTD_H_

#include "errorcodes.h"

#include "ahmifsType.h"

#include "kernel.h"

#define MTD_ABSENT		0
#define MTD_RAM			1
#define MTD_ROM			2
#define MTD_NORFLASH		3
#define MTD_NANDFLASH		4	/* SLC NAND */
#define MTD_DATAFLASH		6
#define MTD_UBIVOLUME		7
#define MTD_MLCNANDFLASH	8	/* MLC NAND (including TLC) */

#define MTD_WRITEABLE		0x400	/* Device is writeable */
#define MTD_BIT_WRITEABLE	0x800	/* Single bits can be flipped */
#define MTD_NO_ERASE		0x1000	/* No erase necessary */
#define MTD_POWERUP_LOCK	0x2000	/* Always locked after reset */

/* Some common devices / combinations of capabilities */
#define MTD_CAP_ROM		0
#define MTD_CAP_RAM		(MTD_WRITEABLE | MTD_BIT_WRITEABLE | MTD_NO_ERASE)
#define MTD_CAP_NORFLASH	(MTD_WRITEABLE | MTD_BIT_WRITEABLE)
#define MTD_CAP_NANDFLASH	(MTD_WRITEABLE)


enum {
	MTD_OPS_PLACE_OOB = 0,
	MTD_OPS_AUTO_OOB = 1,
	MTD_OPS_RAW = 2,
};


#define MTD_ERASE_PENDING	0x01
#define MTD_ERASING		0x02
#define MTD_ERASE_SUSPEND	0x04
#define MTD_ERASE_DONE		0x08
#define MTD_ERASE_FAILED	0x10

#define MTD_FAIL_ADDR_UNKNOWN -1LL


struct nand_oobfree {
	u32 offset;
	u32 length;
};

#define MTD_MAX_OOBFREE_ENTRIES	8
#define MTD_MAX_ECCPOS_ENTRIES	64


/*
 * If the erase fails, fail_addr might indicate exactly which block failed. If
 * fail_addr = MTD_FAIL_ADDR_UNKNOWN, the failure was not at the device level
 * or was not specific to any particular block.
 */
struct erase_info {
	struct mtd_info *mtd;
	u64 addr;
	u64 len;
	u64 fail_addr;
	u32 time;
	u32 retries;
	
	void (*callback) (struct erase_info *self);
	
	u8 state;

	int scrub;
	
};


/**
 * struct mtd_oob_ops - oob operation operands
 * @mode:	operation mode
 *
 * @len:	number of data bytes to write/read
 *
 * @retlen:	number of data bytes written/read
 *
 * @ooblen:	number of oob bytes to write/read
 * @oobretlen:	number of oob bytes written/read
 * @ooboffs:	offset of oob data in the oob area (only relevant when
 *		mode = MTD_OPS_PLACE_OOB or MTD_OPS_RAW)
 * @datbuf:	data buffer - if NULL only oob data are read/written
 * @oobbuf:	oob data buffer
 *
 * Note, it is allowed to read more than one OOB area at one go, but not write.
 * The interface assumes that the OOB write requests program only one page's
 * OOB area.
 */
struct mtd_oob_ops {
	u32       	mode;
	u32		len;
	u32		retlen;
	u32		ooblen;
	u32		oobretlen;
	u32	ooboffs;
	u8		*datbuf;
	u8		*oobbuf;
};


/**
 * struct mtd_ecc_stats - error correction stats
 *
 * @corrected:	number of corrected bits
 * @failed:	number of uncorrectable errors
 * @badblocks:	number of bad blocks in this partition
 * @bbtblocks:	number of blocks reserved for bad block tables
 */
struct mtd_ecc_stats {
	u32 corrected;
	u32 failed;
	u32 badblocks;
	u32 bbtblocks;
};

#define MTD_MAX_OOBFREE_ENTRIES_LARGE	32

#define MTD_MAX_ECCPOS_ENTRIES_LARGE	680

/*
 * Internal ECC layout control structure. For historical reasons, there is a
 * similar, smaller struct nand_ecclayout_user (in mtd-abi.h) that is retained
 * for export to user-space via the ECCGETLAYOUT ioctl.
 * nand_ecclayout should be expandable in the future simply by the above macros.
 */
struct nand_ecclayout {
	u32 eccbytes;
	u32 eccpos[MTD_MAX_ECCPOS_ENTRIES_LARGE];
	u32 oobavail;
	struct nand_oobfree oobfree[MTD_MAX_OOBFREE_ENTRIES_LARGE];
};



struct mtd_info {
	u8 type;
	u32 flags;
	u64 size;	 // Total size of the MTD

	/* "Major" erase size for the device. Naïve users may take this
	 * to be the only erase size available, or may use the more detailed
	 * information below if they desire
	 */
	u32 erasesize;
	/* Minimal writable flash unit size. In case of NOR flash it is 1 (even
	 * though individual bits can be cleared), in case of NAND flash it is
	 * one NAND page (or half, or one-fourths of it), in case of ECC-ed NOR
	 * it is of ECC block size, etc. It is illegal to have writesize = 0.
	 * Any driver registering a struct mtd_info must ensure a writesize of
	 * 1 or larger.
	 */
	u32 writesize;

	/*
	 * Size of the write buffer used by the MTD. MTD devices having a write
	 * buffer can write multiple writesize chunks at a time. E.g. while
	 * writing 4 * writesize bytes to a device with 2 * writesize bytes
	 * buffer the MTD driver can (but doesn't have to) do 2 writesize
	 * operations, but not 4. Currently, all NANDs have writebufsize
	 * equivalent to writesize (NAND page size). Some NOR flashes do have
	 * writebufsize greater than writesize.
	 */
	u32 writebufsize;

	u32 oobsize;   // Amount of OOB data per block (e.g. 16)
	u32 oobavail;  // Available OOB bytes per block

	/*
	 * If erasesize is a power of 2 then the shift is stored in
	 * erasesize_shift otherwise erasesize_shift is zero. Ditto writesize.
	 */
	u32 erasesize_shift;
	u32 writesize_shift;
	/* Masks based on erasesize_shift and writesize_shift */
	u32 erasesize_mask;
	u32 writesize_mask;

	/*
	 * read ops return -EUCLEAN if max number of bitflips corrected on any
	 * one region comprising an ecc step equals or exceeds this value.
	 * Settable by driver, else defaults to ecc_strength.  User can override
	 * in sysfs.  N.B. The meaning of the -EUCLEAN return code has changed;
	 * see Documentation/ABI/testing/sysfs-class-mtd for more detail.
	 */
	u32 bitflip_threshold;

	// Kernel-only stuff starts here.

	char *name;

	int index;
	
	u32 ecc_strength;

	

	/*
	 * Do not call via these pointers, use corresponding mtd_*()
	 * wrappers instead.
	 */
	int (*_erase) (struct mtd_info *mtd, struct erase_info *instr);

	int (*_read) (struct mtd_info *mtd, u64 from, u32 len,
		      u32 *retlen, u8 *buf);
	int (*_write) (struct mtd_info *mtd, u64 to, u32 len,
		       u32 *retlen, const u8 *buf);
	//int (*_panic_write) (struct mtd_info *mtd, loff_t to, size_t len,
	//		     size_t *retlen, const u_char *buf);
	int (*_read_oob) (struct mtd_info *mtd, u64 from,
			  struct mtd_oob_ops *ops);
	int (*_write_oob) (struct mtd_info *mtd, u64 to,
			   struct mtd_oob_ops *ops);
	
	
	int (*_block_isreserved) (struct mtd_info *mtd, u64 ofs);
	int (*_block_isbad) (struct mtd_info *mtd, u64 ofs);
	int (*_block_markbad) (struct mtd_info *mtd, u64 ofs);



	/* ECC status information */
	struct mtd_ecc_stats ecc_stats;

};


static inline int mtd_oobavail(struct mtd_info *mtd, struct mtd_oob_ops *ops)
{
	return ops->mode == MTD_OPS_AUTO_OOB ? mtd->oobavail : mtd->oobsize;
}

int mtd_erase(struct mtd_info *mtd, struct erase_info *instr);


int mtd_read(struct mtd_info *mtd, u64 from, u32 len, u32 *retlen,
	     u8 *buf);
int mtd_write(struct mtd_info *mtd, u64 to, u32 len, u32 *retlen,
	      const u8 *buf);


int mtd_read_oob(struct mtd_info *mtd, u64 from, struct mtd_oob_ops *ops);

static inline int mtd_write_oob(struct mtd_info *mtd, u64 to,
				struct mtd_oob_ops *ops)
{
	ops->retlen = ops->oobretlen = 0;
	if (!mtd->_write_oob)
		return -EOPNOTSUPP;
	if (!(mtd->flags & MTD_WRITEABLE))
		return -EROFS;
	return mtd->_write_oob(mtd, to, ops);
}


static inline void mtd_erase_callback(struct erase_info *instr)
{
	if (instr->callback)
		instr->callback(instr);
}

static inline int mtd_is_bitflip(int err) {
	return err == -EUCLEAN;
}

static inline int mtd_is_eccerr(int err) {
	return err == -EBADMSG;
}

static inline int mtd_is_bitflip_or_eccerr(int err) {
	return mtd_is_bitflip(err) || mtd_is_eccerr(err);
}




#endif /* COMMONSOURCE_AHMI_AHMIFS_MTD_H_ */

