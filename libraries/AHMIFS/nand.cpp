/*
 * nand.cpp
 *
 *  Created on: 2022年3月14日
 *      Author: zeyuc
 */

#include "nand.h"
#include "kernel.h"
#include "bbm.h"
#include <cstring>

#define CONFIG_SYS_MAX_NAND_DEVICE                  (1)
#define CONFIG_SYS_NAND_MAX_CHIPS                   (1)
#define CONFIG_SYS_NAND_BASE                        (0x00000000)

#ifndef CONFIG_SYS_NAND_BASE_LIST
#define CONFIG_SYS_NAND_BASE_LIST { CONFIG_SYS_NAND_BASE }
#endif

int nand_curr_device = -1;

static struct mtd_info *nand_info[CONFIG_SYS_MAX_NAND_DEVICE];


static struct nand_chip nand_chip[CONFIG_SYS_MAX_NAND_DEVICE];
static u64 base_address[CONFIG_SYS_MAX_NAND_DEVICE] = CONFIG_SYS_NAND_BASE_LIST;


static char dev_name[CONFIG_SYS_MAX_NAND_DEVICE][8];

static u64 total_nand_size; /* in kiB */

struct mtd_info *get_nand_dev_by_index(int dev)
{
	if (dev < 0 || dev >= CONFIG_SYS_MAX_NAND_DEVICE || !nand_info[dev] ||
	    !nand_info[dev]->name)
		return NULL;

	return nand_info[dev];
}

int nand_mtd_to_devnum(struct mtd_info *mtd)
{
	int i;

	for (i = 0; i < CONFIG_SYS_MAX_NAND_DEVICE; i++) {
		if (mtd && get_nand_dev_by_index(i) == mtd)
			return i;
	}

	return -ENODEV;
}

/* Register an initialized NAND mtd device with the U-Boot NAND command. */
int nand_register(int devnum, struct mtd_info *mtd)
{
	if (devnum >= CONFIG_SYS_MAX_NAND_DEVICE)
		return -EINVAL;

	nand_info[devnum] = mtd;

	//sprintf(dev_name[devnum], "nand%d", devnum);
	mtd->name = dev_name[devnum];
//
//#ifdef CONFIG_MTD_DEVICE
//	/*
//	 * Add MTD device so that we can reference it later
//	 * via the mtdcore infrastructure (e.g. ubi).
//	 */
//	add_mtd_device(mtd);
//#endif

	total_nand_size += mtd->size / 1024;

	if (nand_curr_device == -1)
		nand_curr_device = devnum;

	return 0;
}


static void nand_init_chip(int i)
{
	struct nand_chip *nand = &nand_chip[i];
	struct mtd_info *mtd = nand_to_mtd(nand);

    u64 base_addr = base_address[i];
	int maxchips = CONFIG_SYS_NAND_MAX_CHIPS;

	if (maxchips < 1)
		maxchips = 1;

	nand->IO_ADDR_R = nand->IO_ADDR_W = (void *)base_addr;

	//if (board_nand_init(nand))
	//	return;

	//if (nand_scan(mtd, maxchips))
	//	return;

	nand_register(i, mtd);
}

void nand_init(void)
{
	static int initialized;

	/*
	 * Avoid initializing NAND Flash multiple times,
	 * otherwise it will calculate a wrong total size.
	 */
	if (initialized) {
        return;
    }
	initialized = 1;


	int i;

	for (i = 0; i < CONFIG_SYS_MAX_NAND_DEVICE; i++)
		nand_init_chip(i);




//	create_mtd_concat();
}




