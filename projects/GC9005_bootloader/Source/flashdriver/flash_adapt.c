#include "flash_adapt.h"
#include "flash_boot_log.h"
#include <stdio.h>


extern int32_t flash_collect_dram_cache_bbm_entries(flash_dram_cache_bbm_entry_t entries[], uint32_t *entry_cnt);



static uint32_t flash_dram_cache_bbm_pack(uint32_t bad_block,
                                          uint32_t replacement_block)
{
#if CONFIG_FLASH_DRAM_CACHE
    return ((replacement_block & FLASH_DRAM_CACHE_BBM_BLOCK_MASK) << 16) |
           (bad_block & FLASH_DRAM_CACHE_BBM_BLOCK_MASK);
#else
	return 0;
#endif
}

static void flash_dram_cache_bbm_sync_limit(const flash_dram_cache_bbm_entry_t *entries,
                                            uint32_t count)
{
#if CONFIG_FLASH_DRAM_CACHE
    volatile uint32_t *rom_limit;
    uint32_t selected_bad_block;
    uint32_t index;
    uint32_t value;

    rom_limit = (volatile uint32_t *)(FLASH_DRAM_CACHE_ROM_BASE_ADDR +
                                      FLASH_DRAM_CACHE_ROM_BBM_LIMIT_OFF);

    value = *rom_limit & 0xFFFF0000u;
    if (count == 0u)
    {
        *rom_limit = value;
        return;
    }

    /*
     * Match the legacy HAL's DRAM-cache helper-ROM threshold:
     * after ascending bad-block discovery is reversed, it uses the smallest
     * bad block when there are fewer than four entries, otherwise the fourth
     * largest bad block. The BBM exporter supplies entries in ascending LBA
     * order, so count - 4 selects that same fourth-largest value.
     */
    index = (count < FLASH_DRAM_CACHE_BBM_LIMIT_DEPTH) ?
        0u : (count - FLASH_DRAM_CACHE_BBM_LIMIT_DEPTH);
    selected_bad_block = entries[index].bad_block;

    value |= (0x10000u -
              (selected_bad_block * FLASH_DRAM_CACHE_BBM_PAGES_PER_BLOCK)) &
             0x0000FFFFu;
    *rom_limit = value;
#endif
}
/**
 * @brief Write a complete remap table into the DRAM cache LUT window.
 *
 * @details The function always rewrites the full hardware window: it first
 *          clears all 32 slots, then writes the requested active entries. This
 *          avoids stale mappings when the new software table has fewer remaps
 *          than the previous one.
 *
 *          The function deliberately does not inspect NAND or BBM internals.
 *          Its only responsibility is translating already-decided software
 *          remap entries into the hardware register window. This keeps hardware
 *          register ownership separate from flash scanning and BBT persistence.
 *
 * @param[in] entries Active LBA-to-PBA replacement entries. May be NULL only
 *                    when @p count is zero.
 * @param[in] count Number of entries to write.
 *
 * @return FLASH_STATUS_OK on success.
 * @return FLASH_STATUS_EINVAL for invalid input pointer or out-of-range block
 *         numbers.
 * @return FLASH_STATUS_ENOMEM if the software table cannot fit in the 32-entry
 *         hardware LUT.
 */
static int32_t flash_dram_cache_bbm_sync(const flash_dram_cache_bbm_entry_t *entries,
                                  uint32_t count)
{
#if CONFIG_FLASH_DRAM_CACHE
#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    (void)entries;
    (void)count;
    return FLASH_STATUS_OK;
#else
    volatile uint32_t *lut;
    uint32_t index;

    if ((entries == 0) && (count > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    if (count > FLASH_DRAM_CACHE_BBM_MAX_ENTRIES)
    {
        return FLASH_STATUS_ENOMEM;
    }

    for (index = 0u; index < count; ++index)
    {
        if ((entries[index].bad_block > FLASH_DRAM_CACHE_BBM_BLOCK_MASK) ||
            (entries[index].replacement_block > FLASH_DRAM_CACHE_BBM_BLOCK_MASK))
        {
            return FLASH_STATUS_EINVAL;
        }
    }

    lut = (volatile uint32_t *)FLASH_DRAM_CACHE_BAD_BLOCK_BASE_ADDR;
    for (index = 0u; index < FLASH_DRAM_CACHE_BBM_MAX_ENTRIES; ++index)
    {
        lut[index] = 0u;
    }
    for (index = 0u; index < count; ++index)
    {
        lut[index] = flash_dram_cache_bbm_pack(entries[index].bad_block,
                                               entries[index].replacement_block);
    }

    flash_dram_cache_bbm_sync_limit(entries, count);
    *(volatile uint32_t *)FLASH_DRAM_CACHE_FLUSH_ADDR = 1u;
    return FLASH_STATUS_OK;
#endif
#else
	return 0;
#endif
}



/**
 * @brief Clear the hardware LUT and flush DRAM cache state.
 *
 * @details The hardware LUT does not carry an explicit valid bit. A zero word
 *          is treated as an unused entry by the existing firmware convention,
 *          so clearing all 32 words removes all software-provided remaps.
 *
 * @return FLASH_STATUS_OK on success.
 */
int32_t flash_dram_cache_bbm_clear(void)
{
#if CONFIG_FLASH_DRAM_CACHE
#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
    return FLASH_STATUS_OK;
#else
    volatile uint32_t *lut;
    uint32_t index;

    lut = (volatile uint32_t *)FLASH_DRAM_CACHE_BAD_BLOCK_BASE_ADDR;
    for (index = 0u; index < FLASH_DRAM_CACHE_BBM_MAX_ENTRIES; ++index)
    {
        lut[index] = 0u;
    }

    flash_dram_cache_bbm_sync_limit(0, 0u);
    *(volatile uint32_t *)FLASH_DRAM_CACHE_FLUSH_ADDR = 1u;
    return FLASH_STATUS_OK;
#endif
#else
	return 0;
#endif
}
/**
 * @brief Export current BBM remaps to the DRAM cache hardware LUT.
 *
 * @details BBM keeps a full logical-to-physical array where identity mappings
 *          mean "read the same physical block as the logical block". The DRAM
 *          cache hardware LUT only needs explicit replacement pairs, so this
 *          helper filters out identity mappings and writes only entries where
 *          `logical_to_physical[lba] != lba`.
 *
 *          The GC9005 DRAM cache LUT has 32 slots. If the software BBT contains
 *          more active remaps than the hardware can represent, this function
 *          returns FLASH_STATUS_ENOMEM instead of silently truncating the table.
 *          Truncation would let hardware read a known bad block.
 *
 *          This function is called after BBM initialization and after a BBT
 *          persist caused by runtime remapping. Keeping both call sites ensures
 *          XIP/DRAM-cache reads see the same replacement table as software BBM.
 *
 * @return FLASH_STATUS_OK when the hardware LUT has been synchronized.
 * @return FLASH_STATUS_EINVAL when the in-RAM BBM table contains an invalid
 *         physical block marker for a logical block.
 * @return FLASH_STATUS_ENOMEM when the active remap count exceeds the DRAM
 *         cache hardware LUT capacity.
 */

int32_t flash_sync_dram_cache_lut(void)
{
#if CONFIG_FLASH_DRAM_CACHE
    flash_dram_cache_bbm_entry_t entries[FLASH_DRAM_CACHE_BBM_MAX_ENTRIES];
    uint32_t logical;
    uint32_t physical;
    uint32_t count;
    int32_t status;

    count = 0u;
    status = flash_collect_dram_cache_bbm_entries(entries, &count);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    status = flash_dram_cache_bbm_sync(entries, count);
    if (status == FLASH_STATUS_OK)
    {
        flash_adapt_log("[FLASH][FlaDrv.Adapt/D] bbm dramcache synced remaps=%lu\r\n",
                             (unsigned long)count);
    }
    return status;
#else
	return 0;
#endif
}


