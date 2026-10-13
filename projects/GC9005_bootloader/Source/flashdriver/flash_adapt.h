#ifndef FLASH_ADAPT_H
#define FLASH_ADAPT_H

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include "flash_cfg.h"


#if CONFIG_FLASH_DRAM_CACHE
/** Base address of the 128-byte DRAM cache bad-block LUT window. */
#define FLASH_DRAM_CACHE_BAD_BLOCK_BASE_ADDR 0x40109000u
/** Base address of the DRAM cache helper ROM/config window. */
#define FLASH_DRAM_CACHE_ROM_BASE_ADDR       0x40109080u
/** Offset of the helper ROM word carrying the bad-block search threshold. */
#define FLASH_DRAM_CACHE_ROM_BBM_LIMIT_OFF   0x1Cu
/** DRAM cache flush register. Writing 1 invalidates stale cache data. */
#define FLASH_DRAM_CACHE_FLUSH_ADDR          0x401060D4u
/** Hardware stores each block number in a 12-bit field. */
#define FLASH_DRAM_CACHE_BBM_BLOCK_MASK      0x0FFFu
/** The helper ROM uses a 64-page block scale for the low 16-bit threshold. */
#define FLASH_DRAM_CACHE_BBM_PAGES_PER_BLOCK 64u
/** Legacy DRAM cache ROM code keys the threshold from at most the first four bad blocks. */
#define FLASH_DRAM_CACHE_BBM_LIMIT_DEPTH     4u
#endif/* CONFIG_FLASH_DRAM_CACHE */


/**
 * @brief Maximum number of remap entries accepted by the DRAM cache hardware.
 *
 * @details The GC9005 DRAM cache reserves 128 bytes at 0x40109000 for the
 *          bad-block LUT. Each entry is one 32-bit word, so the hardware table
 *          can hold at most 32 bad-block replacement pairs.
 */
#define FLASH_DRAM_CACHE_BBM_MAX_ENTRIES 32u

/**
 * @brief One logical bad-block replacement entry for the DRAM cache LUT.
 *
 * @details `bad_block` is the logical block that must not be read directly
 *          from NAND. `replacement_block` is the physical block that should be
 *          used instead. The writer packs these fields into the hardware format
 *          required by the DRAM cache: bits [11:0] hold the bad block and bits
 *          [27:16] hold the replacement block.
 */
typedef struct
{
    /** Logical bad block number consumed by the DRAM cache firmware. */
    uint32_t bad_block;
    /** Physical replacement block number consumed by the DRAM cache firmware. */
    uint32_t replacement_block;
} flash_dram_cache_bbm_entry_t;


/**
 * @brief Replace the GC9005 DRAM cache bad-block LUT with @p entries.
 *
 * @details This function clears the whole 0x40109000-0x40109080 LUT window,
 *          writes @p count packed entries, then flushes the DRAM cache through
 *          its flush register. The caller owns table ordering and should pass
 *          only active remap pairs; unused hardware slots are written as zero.
 *
 *          In mock-backend builds this function validates no hardware and
 *          returns success, because the RAM mock does not expose DRAM cache
 *          registers.
 *
 * @param[in] entries Remap entries to write. May be NULL only when @p count is 0.
 * @param[in] count Number of entries in @p entries; must be <=
 *                  FLASH_DRAM_CACHE_BBM_MAX_ENTRIES.
 *
 * @return FLASH_STATUS_OK on success.
 * @return FLASH_STATUS_EINVAL when @p entries is NULL with nonzero @p count,
 *         or when any block index does not fit in the hardware 12-bit field.
 * @return FLASH_STATUS_ENOMEM when @p count exceeds the hardware LUT capacity.
 */
int32_t flash_sync_dram_cache_lut(void);


/**
 * @brief Clear all GC9005 DRAM cache bad-block LUT entries.
 *
 * @details This writes zero to all 32 hardware LUT words and then flushes the
 *          DRAM cache. It is intended for BBM deinitialization or error paths
 *          where stale hardware remap entries must not survive after software
 *          BBM state has been cleared.
 *
 *          In mock-backend builds this is a no-op and returns success.
 *
 * @return FLASH_STATUS_OK on success.
 */
int32_t flash_dram_cache_bbm_clear(void);

#endif /* FLASH_ADAPT_H */

