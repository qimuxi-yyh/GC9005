/**
 * @file flash_nand_bbm.c
 * @brief Traditional NAND bad-block table and logical remapping layer.
 */

#include "flash_cfg.h"

#include "flash_nand_bbm.h"

#include <stddef.h>
#include <string.h>
#include "flash_drv.h"
#define FLASH_DBG_TAG "FlaDrv.BBM"
#define FLASH_DBG_LEVEL FLASH_DBG_INFO
#include "flash_boot_log.h"


#ifdef CONFIG_FLASH_9005_CFG
#include "flash_adapt.h"
#endif
#ifdef CONFIG_FLASH_9002_CFG
#include "flash_compat.h"
#include "gc9002_flash.h"
#endif


#if CONFIG_FLASH_ENABLE_BBM

extern uint8_t NandFlashBuffer[];

#define FLASH_BBM_MAGIC 0x4E424201u
/** @brief On-flash BBT header version for compatibility checks. */
#define FLASH_BBM_FORMAT_VERSION 1u
#define FLASH_BBM_HEADER_SIZE 24u
/** @brief Block is usable and may hold data/metadata. */
#define FLASH_BBM_STATE_GOOD 0u
/** @brief Block is factory-marked bad (detected by marker scan or policy). */
#define FLASH_BBM_STATE_FACTORY_BAD 1u
/** @brief Block was retired at runtime due to erase/program failure. */
#define FLASH_BBM_STATE_WORN_BAD 2u
/** @brief Block reserved for BBM bookkeeping (remap pool, BBT copies). */
#define FLASH_BBM_STATE_RESERVED 3u
/** @brief Invalid mapping value used to initialize LBA->PBA table. */
#define FLASH_BBM_INVALID_BLOCK 0xFFFFFFFFu
/** @brief Total BBT copies persisted: primary + backup copies. */
#define FLASH_BBM_COPY_COUNT 2u
/** @brief Boot-region blocks (0-3) hold the XIP bootloader and are never
 * factory-bad-marked or remapped, matching the legacy HAL whose bad-block
 * scan starts at block 4. Remapping them would redirect XIP fetches to
 * empty replacement blocks. */
#define FLASH_BBM_RESERVED_BOOT_BLOCKS 4u

typedef struct
{
    uint32_t magic;
    uint8_t version;
    uint8_t reserved;
    uint16_t remap_items;
    uint32_t total_blocks;
    uint32_t sequence;
    uint32_t pool_start;
    uint16_t pool_size;
    uint16_t pool_consumed;
} flash_bbm_disk_header_t;

typedef struct
{
    uint16_t logical_block;
    uint16_t physical_block;
} flash_bbm_disk_remap_entry_t;

typedef struct
{
    uint32_t logical_to_physical[CONFIG_FLASH_BBM_MAX_BLOCKS]; /**< LBA to PBA map. */
    uint8_t block_state[CONFIG_FLASH_BBM_MAX_BLOCKS];          /**< Per-PBA state byte. */
    uint32_t logical_capacity;     /**< Logical capacity after tail reservations. */
    uint32_t logical_block_count;  /**< Number of LBAs visible to upper layers. */
    uint32_t remap_pool_start;     /**< First PBA in replacement pool. */
    uint32_t remap_pool_count;     /**< Requested number of replacement PBAs. */
    uint32_t remap_pool_min;       /**< Minimum replacement PBAs, from init config. */
    uint32_t bbt_reserved_start;   /**< First PBA in persisted BBT area. */
    uint32_t spare_search_start;   /**< First tail PBA searched for BBM metadata. */
    uint32_t primary_block;        /**< Active primary BBT PBA. */
    uint32_t mirror_block;         /**< Active mirror BBT PBA. */
    uint32_t sequence;             /**< Current BBT sequence number. */
    uint32_t free_remap_count;     /**< Replacement PBAs not currently mapped. */
    uint32_t pool_consumed;        /**< Replacement PBAs ever allocated. */
    uint32_t factory_bad_count;    /**< Bad PBAs found during factory marker scan. */
    uint32_t worn_bad_count;       /**< PBAs retired while rewriting data/metadata. */
    int initialized;               /**< Nonzero after BBM map is ready. */
} flash_nand_bbm_context_t;

/** Runtime BBM mapping, state counters, and persisted BBT placement. */
#if !CONFIG_FLASH_ENABLE_NOR_FLASH
#define g_flash_nand_bbm_context (*(flash_nand_bbm_context_t *)CONFIG_FLASH_HYPERRAM_BBM_CONTEXT_ADDR)
/** BBM-only parameter snapshot returned to IF/RMW during init. */
#define g_flash_nand_bbm_params (*(flash_bbm_param_t *)CONFIG_FLASH_HYPERRAM_BBM_PARAMS_ADDR)
/** Debug snapshot used by shell BBT dump command. */
#define g_flash_nand_bbm_debug (*(flash_nand_bbm_debug_t *)CONFIG_FLASH_HYPERRAM_BBM_DEBUG_ADDR)
/**
 * @brief Scratch LBA->PBA map used while selecting the newest persisted BBT.
 *
 * @details This buffer is used to avoid allocating large temporary arrays on
 *          the task stack during init and BBT scanning.
 */
static uint32_t * const g_flash_bbm_best_map = (uint32_t *)CONFIG_FLASH_HYPERRAM_BBM_BEST_MAP_ADDR;
/**
 * @brief Scratch per-PBA state table used while selecting the newest persisted BBT.
 *
 * @details Mirrors g_flash_nand_bbm_context.block_state for the best candidate
 *          BBT copy found during scanning.
 */
static uint8_t * const g_flash_bbm_best_state = (uint8_t *)CONFIG_FLASH_HYPERRAM_BBM_BEST_STATE_ADDR;
/**
 * @brief Dedicated one-page scratch buffer for persisted BBT serialization.
 *
 * @details Do not use the HAL global NandFlashBuffer here because lower NAND
 *          paths also use it as a work buffer. Keeping BBT metadata in a
 *          BBM-owned page buffer keeps CRC calculation and page program
 *          operating on the same bytes.
 */
static uint8_t * const g_flash_bbm_page_buffer = (uint8_t *)CONFIG_FLASH_HYPERRAM_BBM_PAGE_BUFFER_ADDR;
#else
static flash_nand_bbm_context_t g_flash_nand_bbm_context;
static flash_bbm_param_t        g_flash_nand_bbm_params;
static flash_nand_bbm_debug_t   g_flash_nand_bbm_debug;
static uint32_t                 g_flash_bbm_best_map[CONFIG_FLASH_BBM_MAX_BLOCKS];
static uint8_t                  g_flash_bbm_best_state[CONFIG_FLASH_BBM_MAX_BLOCKS];
static uint8_t                  g_flash_bbm_page_buffer[CONFIG_FLASH_MAX_PAGE_SIZE];
#endif

/**
 * @brief Clear BBM runtime state.
 *
 * @details Resets the in-RAM mapping table, block state table, and public
 *          parameter snapshots. Upper layers must call flash_nand_bbm_init()
 *          again after this reset.
 *
 * @return None.
 */
static void flash_nand_bbm_reset_state(void);
/**
 * @brief Round a value down to an alignment boundary.
 *
 * @param value Input value.
 * @param align Alignment size in bytes. When zero, no alignment is applied.
 *
 * @return The largest value <= @p value aligned to @p align.
 */
/**
 * @brief Calculate CRC32 for BBT header/table validation.
 *
 * @param data Input buffer.
 * @param len Number of bytes to process.
 *
 * @return CRC32 value.
 */
static uint32_t flash_bbm_crc32(const void *data, uint32_t len);
/**
 * @brief Verify BBM has been initialized.
 *
 * @return FLASH_STATUS_OK when initialized, otherwise FLASH_STATUS_EPERM.
 */
static int32_t flash_bbm_check_ready(void);
/**
 * @brief Validate a logical byte range against BBM logical capacity.
 *
 * @param addr Logical start address (post-BBM).
 * @param len Number of bytes.
 *
 * @return FLASH_STATUS_OK when within bounds, otherwise FLASH_STATUS_EINVAL.
 */
/**
 * @brief Check whether a physical block may be used by BBM.
 *
 * @param block Physical block index (PBA).
 *
 * @return Nonzero when usable (good), otherwise zero.
 */
static int flash_bbm_is_block_usable(uint32_t block);
/**
 * @brief Check whether a physical block may hold persisted BBT metadata.
 *
 * @param block Physical block index (PBA).
 *
 * @return Nonzero when allowed, otherwise zero.
 *
 * @note BBM keeps BBT copies in a fixed-size tail window so that bad blocks
 *       near the end do not keep shrinking user-visible logical capacity.
 */
static int flash_bbm_can_hold_bbt(uint32_t block);
/**
 * @brief Read one whole physical block into RAM.
 *
 * @param block Physical block index (PBA).
 * @param data Destination buffer for one whole block.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_bbm_read_block_first_page(uint32_t block, uint8_t *data);
/**
 * @brief Erase a physical block and program its first page.
 *
 * @param block Physical block index (PBA).
 * @param data Source buffer containing exactly one page of bytes.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_bbm_prog_physical_first_page(uint32_t block, const uint8_t *data);
/**
 * @brief Erase and program one whole physical block.
 *
 * @param block Physical block index (PBA).
 * @param data Source buffer containing exactly one block of bytes.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_bbm_prog_physical_block(uint32_t block, const uint8_t *data);
/**
 * @brief Find a metadata-capable PBA by scanning backward.
 *
 * @param start First allowed PBA (inclusive).
 * @param end One-past-last PBA (exclusive).
 * @param exclude PBA to skip (typically the current primary when picking mirror).
 * @param[out] block_out Selected PBA.
 *
 * @return FLASH_STATUS_OK on success, otherwise FLASH_STATUS_ENOTFOUND or error.
 */
static int32_t flash_bbm_find_good_block_from_end(uint32_t start, uint32_t end, uint32_t exclude, uint32_t *block_out);
/**
 * @brief Count PBAs that can hold BBT copies in a half-open range.
 *
 * @param start First PBA (inclusive).
 * @param end One-past-last PBA (exclusive).
 *
 * @return Candidate block count.
 */
static uint32_t flash_bbm_count_bbt_candidates(uint32_t start, uint32_t end);
/**
 * @brief Compute first tail block searched for BBM metadata.
 *
 * @param info Physical geometry returned by DRV probe.
 *
 * @return First PBA index included in the tail search window.
 */
static uint32_t flash_bbm_bbt_search_start(const flash_info_t *info);
/**
 * @brief Count good PBAs in a half-open range.
 *
 * @param start First PBA (inclusive).
 * @param end One-past-last PBA (exclusive).
 *
 * @return Number of PBAs currently marked usable.
 */
static uint32_t flash_bbm_count_good_blocks(uint32_t start, uint32_t end);
/**
 * @brief Count replacement pool PBAs not currently mapped.
 *
 * @return Number of free PBAs in the replacement pool.
 */
static uint32_t flash_bbm_count_free_remap_blocks(void);
static uint32_t flash_bbm_count_remap_items(void);
static int flash_bbm_is_pool_block_free(uint32_t block);
static void flash_bbm_retire_block(uint32_t block);
/**
 * @brief Allocate one free replacement PBA from the remap pool.
 *
 * @param[out] block_out Allocated replacement PBA.
 *
 * @return FLASH_STATUS_OK on success, or FLASH_STATUS_EFULL when pool is empty.
 */
static int32_t flash_bbm_alloc_remap_block(uint32_t *block_out);
static int32_t flash_bbm_find_bbt_replacement(uint32_t exclude_a, uint32_t exclude_b, uint32_t *block_out);
/**
 * @brief Load and validate one persisted BBT copy.
 *
 * @param block PBA containing the candidate BBT copy.
 * @param[out] header Output header parsed from flash.
 *
 * @return FLASH_STATUS_OK when the copy is valid, otherwise FLASH_STATUS_ENOTFOUND
 *         or another negative flash_status_t value.
 */
static int32_t flash_bbm_read_table_from_block(uint32_t block, flash_bbm_disk_header_t *header);
/**
 * @brief Serialize and write current BBT to one PBA.
 *
 * @param block Destination PBA.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_bbm_write_table_to_block(uint32_t block);
/**
 * @brief Persist current BBT to primary and mirror copies.
 *
 * @details Increments the sequence number and writes a new primary copy, then
 *          writes (or updates) a mirror copy for redundancy.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_bbm_persist_table(void);
/**
 * @brief Search existing BBT copies and load the newest valid one.
 *
 * @return FLASH_STATUS_OK when a valid copy is found and loaded, otherwise
 *         FLASH_STATUS_ENOTFOUND or another negative flash_status_t value.
 */
static int32_t flash_bbm_load_existing_table(void);
/**
 * @brief Validate persisted factory-bad states against current raw markers.
 *
 * @return FLASH_STATUS_OK when the BBT still matches raw factory markers,
 *         otherwise FLASH_STATUS_ENOTFOUND to force rebuilding.
 */
static int32_t flash_bbm_validate_factory_marks(void);
/**
 * @brief Build a new BBT and persist it to flash.
 *
 * @details When no valid BBT exists, BBM constructs an initial mapping table
 *          and chooses blocks for the replacement pool and BBT copies.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_bbm_build_new_table(void);
/**
 * @brief Replace a failed physical block in one logical mapping.
 *
 * @param logical_block Logical block index (LBA).
 * @param failed_physical Failed physical block index (PBA).
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_bbm_set_mapping_after_write(uint32_t logical_block,
                                                 uint32_t failed_physical,
                                                 const uint8_t *block_data);
static int32_t flash_bbm_set_mapping_after_erase(uint32_t logical_block, uint32_t failed_physical);
/**
 * @brief Rewrite one logical block, remapping on program failure.
 *
 * @param logical_block Logical block index (LBA).
 * @param block_data Source buffer containing exactly one logical block.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
static int32_t flash_bbm_rewrite_logical_block(uint32_t logical_block, const uint8_t *block_data);
/**
 * @brief Copy BBM runtime counters into public parameter/debug snapshots.
 *
 * @return None.
 */
static void flash_bbm_sync_params(void);
static int32_t flash_nand_bbm_init_from_probed_flash(const flash_nand_bbm_config_t *cfg);
static int32_t flash_bbm_erase_logical_block(uint32_t logical_block);


int32_t flash_nand_bbm_init(const flash_nand_bbm_config_t *cfg)
{
    const flash_info_t *info;

    FLASH_LOG_I("bbm init enter");

    flash_nand_bbm_reset_state();
    info = flash_drv_get_info();
    if ((info == 0) || (info->type != FLASH_TYPE_NAND))
    {
        FLASH_LOG_I("bbm init not nand info=0x%08lx", (unsigned long)info);
        return FLASH_STATUS_ENOTSUP;
    }
    if ((cfg == 0) ||
        (cfg->total_blocks == 0u) ||
        (cfg->total_blocks > 65535u) ||
        (cfg->total_blocks > CONFIG_FLASH_BBM_MAX_BLOCKS) ||
        (cfg->pages_per_block == 0u) ||
        (cfg->page_data_size == 0u) ||
        (cfg->page_data_size > CONFIG_FLASH_MAX_PAGE_SIZE) ||
        (cfg->remap_pool_min == 0u) ||
        (cfg->remap_pool_min > CONFIG_FLASH_BBM_MAX_POOL_SIZE) ||
        (cfg->total_blocks != info->block_count) ||
        (cfg->pages_per_block != info->pages_per_block) ||
        (cfg->page_data_size != info->page_size) ||
        (CONFIG_FLASH_BBM_BBT_WINDOW_SIZE < 2u))
    {
        FLASH_LOG_E("bbm init invalid cfg total=%lu blocks=%lu ppb=%lu page=%lu",
                       (unsigned long)(cfg ? cfg->total_blocks : 0u),
                       (unsigned long)(info ? info->block_count : 0u),
                       (unsigned long)(cfg ? cfg->pages_per_block : 0u),
                       (unsigned long)(cfg ? cfg->page_data_size : 0u));
        return FLASH_STATUS_EINVAL;
    }

#if CONFIG_FLASH_HAL_BBM_BYPASS
    flash_hal_bbm_set_bypass(1);
#endif

    return flash_nand_bbm_init_from_probed_flash(cfg);
}

static int32_t flash_nand_bbm_init_from_probed_flash(const flash_nand_bbm_config_t *cfg)
{
    const flash_info_t *info;
    int32_t status;

    info = flash_drv_get_info();
    if ((info == 0) || (info->type != FLASH_TYPE_NAND) || (cfg == 0))
    {
        return FLASH_STATUS_ENOTSUP;
    }
    if ((info->page_size > CONFIG_FLASH_MAX_PAGE_SIZE) ||
        (info->block_size > CONFIG_FLASH_RMW_BUFFER_SIZE) ||
        (info->block_count > CONFIG_FLASH_BBM_MAX_BLOCKS) ||
        (info->block_count > 65535u) ||
        (info->pages_per_block == 0u))
    {
        FLASH_LOG_E("geometry unsupported page=%lu block=%lu count=%lu ppb=%lu",
              (unsigned long)info->page_size,
              (unsigned long)info->block_size,
              (unsigned long)info->block_count,
              (unsigned long)info->pages_per_block);
        FLASH_LOG_E("bbm geometry unsupported page=%lu block=%lu count=%lu ppb=%lu",
                       (unsigned long)info->page_size,
                       (unsigned long)info->block_size,
                       (unsigned long)info->block_count,
                       (unsigned long)info->pages_per_block);
        return FLASH_STATUS_ENOMEM;
    }

    FLASH_LOG_I("bbm init geometry blocks=%lu block_size=%lu pages_per_block=%lu page=%lu",
                   (unsigned long)info->block_count,
                   (unsigned long)info->block_size,
                   (unsigned long)info->pages_per_block,
                   (unsigned long)info->page_size);

    flash_nand_bbm_reset_state();
    memset(g_flash_nand_bbm_context.logical_to_physical, 0xFF,
           sizeof(g_flash_nand_bbm_context.logical_to_physical));
    g_flash_nand_bbm_context.spare_search_start = flash_bbm_bbt_search_start(info);
    g_flash_nand_bbm_context.remap_pool_min = cfg->remap_pool_min;

    status = flash_bbm_load_existing_table();
    if (status != FLASH_STATUS_OK)
    {
        FLASH_LOG_W("bbm no valid table status=%d, build new", (int)status);
        status = flash_bbm_build_new_table();
        if (status != FLASH_STATUS_OK)
        {
            FLASH_LOG_E("bbm build new failed status=%d", (int)status);
            return status;
        }
        //不存在坏块表，创建新表后，往寄存器内写表
    }
    else
    {
        //存在坏块表，往寄存器内写表
        FLASH_LOG_I("bbm load existing ok seq=%lu primary=%lu mirror=%lu",
                       (unsigned long)g_flash_nand_bbm_context.sequence,
                       (unsigned long)g_flash_nand_bbm_context.primary_block,
                       (unsigned long)g_flash_nand_bbm_context.mirror_block);
    }

    g_flash_nand_bbm_context.logical_capacity =
        g_flash_nand_bbm_context.logical_block_count * info->block_size;
    g_flash_nand_bbm_context.free_remap_count = flash_bbm_count_free_remap_blocks();
    flash_bbm_sync_params();
    //status = flash_sync_dram_cache_lut();
    //if (status != FLASH_STATUS_OK)
    //{
        //FLASH_LOG_E("bbm dramcache sync failed status=%d", (int)status);
        //return status;
    //}

    g_flash_nand_bbm_context.initialized = 1;
    FLASH_LOG_I("bbm init ok logical_blocks=%lu cap=%lu pool=[%lu,%lu) free=%lu factory=%lu worn=%lu",
                   (unsigned long)g_flash_nand_bbm_context.logical_block_count,
                   (unsigned long)g_flash_nand_bbm_context.logical_capacity,
                   (unsigned long)g_flash_nand_bbm_context.remap_pool_start,
                   (unsigned long)g_flash_nand_bbm_context.bbt_reserved_start,
                   (unsigned long)g_flash_nand_bbm_context.free_remap_count,
                   (unsigned long)g_flash_nand_bbm_context.factory_bad_count,
                   (unsigned long)g_flash_nand_bbm_context.worn_bad_count);
    return FLASH_STATUS_OK;
}

/**
 * @brief Reset BBM internal state, cached parameters, and debug snapshot.
 *
 * @param None.
 * @return None.
 */
static void flash_nand_bbm_reset_state(void)
{
    memset(&g_flash_nand_bbm_context, 0, sizeof(g_flash_nand_bbm_context));
    memset(&g_flash_nand_bbm_params, 0, sizeof(g_flash_nand_bbm_params));
    memset(&g_flash_nand_bbm_debug, 0, sizeof(g_flash_nand_bbm_debug));
}

/**
 * @brief Clear BBM cached mapping and debug state.
 *
 * @param None.
 * @return None.
 */
void flash_nand_bbm_deinit(void)
{
#if CONFIG_FLASH_DRAM_CACHE
    (void)flash_dram_cache_bbm_clear();
#endif
    flash_nand_bbm_reset_state();
}


/**
 * @brief Check whether a Physical Block Address falls within the valid range.
 * //fix：4262,check physical_block is valid block
 *
 * @param[in] pba Physical block address to validate.
 * @return Nonzero when pba is within [0, block_count); zero otherwise (including
 *         FLASH_BBM_INVALID_BLOCK / 0xFFFFFFFF).
 */
static int32_t flash_bbm_is_valid_pba(uint32_t pba)
{
    const flash_info_t *info = flash_drv_get_info();
    return ((info != 0) && (pba < info->block_count)) ? 1 : 0;
}

int32_t flash_nand_bbm_read(uint32_t lba, uint8_t *buf, uint32_t count)
{
    const flash_info_t *info;
    uint32_t physical_block;
    uint32_t block;
    uint32_t page;
    int32_t status;

    status = flash_bbm_check_ready();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }
    if ((buf == 0) && (count > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    if ((count > 0u) && ((lba >= g_flash_nand_bbm_context.logical_block_count) ||
                         ((g_flash_nand_bbm_context.logical_block_count - lba) < count)))
    {
        return FLASH_STATUS_EINVAL;
    }

    info = flash_drv_get_info();
    if (info == 0)
    {
        return FLASH_STATUS_EPERM;
    }

    for (block = 0u; block < count; ++block)
    {
        physical_block = g_flash_nand_bbm_context.logical_to_physical[lba + block];
        //fix：4262,check physical_block is valid block
        if (!flash_bbm_is_valid_pba(physical_block))
        {
            return FLASH_STATUS_EINVAL;
        }
        FLASH_LOG_I("bbm read block lba=%lu pba=%lu count_index=%lu/%lu",
                       (unsigned long)(lba + block),
                       (unsigned long)physical_block,
                       (unsigned long)(block + 1u),
                       (unsigned long)count);
        for (page = 0u; page < info->pages_per_block; ++page)
        {
            uint32_t page_index;
            uint8_t *dst;

            page_index = (physical_block * info->pages_per_block) + page;
            dst = buf + (((block * info->pages_per_block) + page) * info->page_size);

            status = flash_drv_read_page(page_index, 0u, dst, info->page_size);
            if (status != FLASH_STATUS_OK)
            {
                /* Single retry to filter transient read-disturb or
                 * charge-loss glitches.  Do NOT retire the block here:
                 * read failures are data-level events; the physical
                 * block may still be viable after an erase cycle. */
                status = flash_drv_read_page(page_index, 0u, dst, info->page_size);
                if (status != FLASH_STATUS_OK)
                {
                    FLASH_LOG_E("bbm read fail lba=%lu pba=%lu page=%lu status=%d",
                                   (unsigned long)(lba + block),
                                   (unsigned long)physical_block,
                                   (unsigned long)page, (int)status);
                    return FLASH_STATUS_EIO;
                }
                FLASH_LOG_W("bbm read recovered lba=%lu pba=%lu page=%lu",
                               (unsigned long)(lba + block),
                               (unsigned long)physical_block,
                               (unsigned long)page);
            }
        }
    }

    return FLASH_STATUS_OK;
}

int32_t flash_nand_bbm_write(uint32_t lba, const uint8_t *buf, uint32_t count)
{
    const flash_info_t *info;
    uint32_t block;
    int32_t status;

    status = flash_bbm_check_ready();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }
    if ((buf == 0) && (count > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    if ((count > 0u) && ((lba >= g_flash_nand_bbm_context.logical_block_count) ||
                         ((g_flash_nand_bbm_context.logical_block_count - lba) < count)))
    {
        return FLASH_STATUS_EINVAL;
    }

    info = flash_drv_get_info();
    if (info == 0)
    {
        return FLASH_STATUS_EPERM;
    }

    for (block = 0u; block < count; ++block)
    {
        FLASH_LOG_I("bbm write block lba=%lu pba=%lu count_index=%lu/%lu",
                       (unsigned long)(lba + block),
                       (unsigned long)g_flash_nand_bbm_context.logical_to_physical[lba + block],
                       (unsigned long)(block + 1u),
                       (unsigned long)count);
        status = flash_bbm_rewrite_logical_block(lba + block,
                                                 buf + (block * info->block_size));
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }
    }

    flash_bbm_sync_params();
    return FLASH_STATUS_OK;
}

int32_t flash_nand_bbm_erase(uint32_t lba, uint32_t count)
{
    uint32_t block;
    int32_t status;

    status = flash_bbm_check_ready();
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }
    if ((count > 0u) && ((lba >= g_flash_nand_bbm_context.logical_block_count) ||
                         ((g_flash_nand_bbm_context.logical_block_count - lba) < count)))
    {
        return FLASH_STATUS_EINVAL;
    }

    for (block = 0u; block < count; ++block)
    {
        FLASH_LOG_I("bbm erase block lba=%lu pba=%lu count_index=%lu/%lu",
                       (unsigned long)(lba + block),
                       (unsigned long)g_flash_nand_bbm_context.logical_to_physical[lba + block],
                       (unsigned long)(block + 1u),
                       (unsigned long)count);
        status = flash_bbm_erase_logical_block(lba + block);
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }
    }

    flash_bbm_sync_params();
    return FLASH_STATUS_OK;
}

uint32_t flash_nand_bbm_get_capacity(void)
{
    return g_flash_nand_bbm_context.initialized ?
        g_flash_nand_bbm_context.logical_block_count : 0u;
}

void flash_nand_bbm_get_debug(flash_nand_bbm_debug_t *debug)
{
    if ((debug == 0) || !g_flash_nand_bbm_context.initialized)
    {
        return;
    }

    *debug = g_flash_nand_bbm_debug;
}

int32_t flash_nand_bbm_get_block_state(uint32_t block, flash_nand_bbm_block_state_t *state_out)
{
    const flash_info_t *info;
    uint8_t state;

    if (!g_flash_nand_bbm_context.initialized)
    {
        return FLASH_STATUS_EPERM;
    }
    if (state_out == 0)
    {
        return FLASH_STATUS_EINVAL;
    }

    info = flash_drv_get_info();
    if ((info == 0) || (info->type != FLASH_TYPE_NAND) || (block >= info->block_count))
    {
        return FLASH_STATUS_EINVAL;
    }

    state = g_flash_nand_bbm_context.block_state[block];
    if (state > FLASH_NAND_BBM_BLOCK_RESERVED)
    {
        return FLASH_STATUS_EIO;
    }

    *state_out = (flash_nand_bbm_block_state_t)state;
    return FLASH_STATUS_OK;
}

int32_t flash_nand_bbm_debug_read_block_first_page(uint32_t block, uint8_t *data, uint32_t len)
{
    const flash_info_t *info;

    if (!g_flash_nand_bbm_context.initialized)
    {
        return FLASH_STATUS_EPERM;
    }
    if (data == 0)
    {
        return FLASH_STATUS_EINVAL;
    }

    info = flash_drv_get_info();
    if ((info == 0) || (info->type != FLASH_TYPE_NAND) || (block >= info->block_count) ||
        (len < info->page_size))
    {
        return FLASH_STATUS_EINVAL;
    }

    return flash_bbm_read_block_first_page(block, data);
}

int32_t flash_nand_bbm_reinit(void)
{
    const flash_info_t *info;
    flash_nand_bbm_config_t cfg;

    if (!g_flash_nand_bbm_context.initialized)
    {
        return FLASH_STATUS_EPERM;
    }

    info = flash_drv_get_info();
    if ((info == 0) || (info->type != FLASH_TYPE_NAND))
    {
        return FLASH_STATUS_ENOTSUP;
    }

    memset(&cfg, 0, sizeof(cfg));
    cfg.total_blocks = info->block_count;
    cfg.pages_per_block = info->pages_per_block;
    cfg.page_data_size = info->page_size;
    cfg.remap_pool_min = (uint8_t)CONFIG_FLASH_BBM_REMAP_POOL_MIN;

    return flash_nand_bbm_init(&cfg);
}

int32_t flash_nand_bbm_physical_erase_block(uint32_t pba)
{
    const flash_info_t *info;
    uint32_t addr;

    info = flash_drv_get_info();
    if ((info == 0) || (info->type != FLASH_TYPE_NAND))
    {
        return FLASH_STATUS_ENOTSUP;
    }
    if (pba >= info->block_count)
    {
        return FLASH_STATUS_EINVAL;
    }

    addr = pba * info->block_size;
    return flash_drv_erase_unit(addr);
}

int32_t flash_nand_bbm_get_physical_block(uint32_t lba, uint32_t *pba_out)
{
    if (!g_flash_nand_bbm_context.initialized)
    {
        return FLASH_STATUS_EPERM;
    }
    if (pba_out == 0)
    {
        return FLASH_STATUS_EINVAL;
    }
    if (lba >= g_flash_nand_bbm_context.logical_block_count)
    {
        return FLASH_STATUS_EINVAL;
    }

    *pba_out = g_flash_nand_bbm_context.logical_to_physical[lba];
    return FLASH_STATUS_OK;
}

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
void flash_nand_bbm_test_reset_state(void)
{
    flash_nand_bbm_reset_state();
}

int32_t flash_nand_bbm_test_get_physical_block(uint32_t logical_block, uint32_t *physical_block)
{
    if (physical_block == 0)
    {
        return FLASH_STATUS_EINVAL;
    }

    if (!g_flash_nand_bbm_context.initialized ||
        (logical_block >= g_flash_nand_bbm_context.logical_block_count))
    {
        return FLASH_STATUS_EPERM;
    }

    *physical_block = g_flash_nand_bbm_context.logical_to_physical[logical_block];
    return FLASH_STATUS_OK;
}

int32_t flash_nand_bbm_test_force_persist(void)
{
    if (!g_flash_nand_bbm_context.initialized)
    {
        return FLASH_STATUS_EPERM;
    }

    return flash_bbm_persist_table();
}

int32_t flash_nand_bbm_test_set_sequence(uint32_t sequence)
{
    if (!g_flash_nand_bbm_context.initialized)
    {
        return FLASH_STATUS_EPERM;
    }

    g_flash_nand_bbm_context.sequence = sequence;
    flash_bbm_sync_params();
    return FLASH_STATUS_OK;
}

int32_t flash_nand_bbm_test_write_copy(uint32_t block, uint32_t sequence)
{
    if (!g_flash_nand_bbm_context.initialized || (block >= flash_drv_get_info()->block_count))
    {
        return FLASH_STATUS_EPERM;
    }

    g_flash_nand_bbm_context.sequence = sequence;
    return flash_bbm_write_table_to_block(block);
}
#endif

/**
 * @brief Compute CRC32 over a memory range (polynomial 0xEDB88320).
 *
 * @param[in] data Input buffer.
 * @param[in] len  Number of bytes.
 * @return CRC32 value.
 */
static uint32_t flash_bbm_crc32(const void *data, uint32_t len)
{
    const uint8_t *bytes;
    uint32_t crc;
    uint32_t i;
    uint8_t bit;

    bytes = (const uint8_t *)data;
    crc = 0xFFFFFFFFu;
    for (i = 0u; i < len; ++i)
    {
        crc ^= bytes[i];
        for (bit = 0u; bit < 8u; ++bit)
        {
            if ((crc & 1u) != 0u)
            {
                crc = (crc >> 1) ^ 0xEDB88320u;
            }
            else
            {
                crc >>= 1;
            }
        }
    }

    return ~crc;
}

/**
 * @brief Verify BBM has been initialized.
 *
 * @param None.
 * @return FLASH_STATUS_OK when ready; otherwise FLASH_STATUS_EPERM.
 */
static int32_t flash_bbm_check_ready(void)
{
    return g_flash_nand_bbm_context.initialized ? FLASH_STATUS_OK : FLASH_STATUS_EPERM;
}

/**
 * @brief Check whether a physical block is usable for logical mapping.
 *
 * @param[in] block Physical block index.
 * @return Nonzero when usable; otherwise zero.
 */
static int flash_bbm_is_block_usable(uint32_t block)
{
    if (block >= CONFIG_FLASH_BBM_MAX_BLOCKS)
    {
        return 0;
    }

    return (g_flash_nand_bbm_context.block_state[block] == FLASH_BBM_STATE_GOOD) ? 1 : 0;
}


/**
 * @brief Check whether a physical block may store a BBT copy.
 *
 * @param[in] block Physical block index.
 * @return Nonzero when eligible; otherwise zero.
 */
static int flash_bbm_can_hold_bbt(uint32_t block)
{
    uint8_t state;

    if (block >= CONFIG_FLASH_BBM_MAX_BLOCKS)
    {
        return 0;
    }

    state = g_flash_nand_bbm_context.block_state[block];
    return ((state == FLASH_BBM_STATE_GOOD) || (state == FLASH_BBM_STATE_RESERVED)) ? 1 : 0;
}

/**
 * @brief Check whether a block is still viable as a BBT slot
 *        (not retired / not factory-bad).
 *
 * @param[in] block Physical block index.
 * @return Nonzero when the block may still host a BBT copy; zero otherwise.
 */
static int flash_bbm_block_ok_for_bbt(uint32_t block)
{
    uint8_t state;

    if (block >= CONFIG_FLASH_BBM_MAX_BLOCKS)
    {
        return 0;
    }

    state = g_flash_nand_bbm_context.block_state[block];
    return (state != FLASH_BBM_STATE_WORN_BAD &&
            state != FLASH_BBM_STATE_FACTORY_BAD) ? 1 : 0;
}

/**
 * @brief Roll back persist context safely, never pointing to retired blocks.
 *
 * @param[in] old_seq  Sequence number to restore.
 * @param[in] old_pri  Primary block to restore (set to INVALID if now bad).
 * @param[in] old_mir  Mirror block to restore (set to INVALID if now bad).
 */
static void flash_bbm_rollback_persist(uint32_t old_seq, uint32_t old_pri,
                                       uint32_t old_mir)
{
    g_flash_nand_bbm_context.sequence = old_seq;
    g_flash_nand_bbm_context.primary_block =
        flash_bbm_block_ok_for_bbt(old_pri) ? old_pri : FLASH_BBM_INVALID_BLOCK;
    g_flash_nand_bbm_context.mirror_block =
        flash_bbm_block_ok_for_bbt(old_mir) ? old_mir : FLASH_BBM_INVALID_BLOCK;
}

/**
 * @brief Read the first page of a physical block into @p data.
 *
 * @param[in]  block Physical block index.
 * @param[out] data  Destination buffer of page_size bytes.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
static int32_t flash_bbm_read_block_first_page(uint32_t block, uint8_t *data)
{
    const flash_info_t *info;

    info = flash_drv_get_info();
    return flash_drv_read_page(block * info->pages_per_block, 0u, data, info->page_size);
}

/**
 * @brief Erase a physical block and program only its first page.
 *
 * @param[in] block Physical block index.
 * @param[in] data  Source buffer of page_size bytes.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
static int32_t flash_bbm_prog_physical_first_page(uint32_t block, const uint8_t *data)
{
    const flash_info_t *info;
    int32_t status;

    info = flash_drv_get_info();
    status = flash_drv_erase_unit(block * info->block_size);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    status = flash_drv_prog_page(block * info->pages_per_block, data, info->page_size);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    return FLASH_STATUS_OK;
}

/**
 * @brief Erase and program a full physical block from @p data.
 *
 * @param[in] block Physical block index.
 * @param[in] data  Source buffer of block_size bytes.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
static int32_t flash_bbm_prog_physical_block(uint32_t block, const uint8_t *data)
{
    const flash_info_t *info;
    uint32_t page;
    uint32_t pages_per_block;
    uint32_t first_page;
    uint32_t attempt;
    int32_t status;

    info = flash_drv_get_info();
    pages_per_block = info->pages_per_block;
    first_page = block * pages_per_block;

    FLASH_LOG_I("bbm prog physical block pba=%lu addr=0x%08lx pages=%lu",
                   (unsigned long)block,
                   (unsigned long)(block * info->block_size),
                   (unsigned long)pages_per_block);

    for (attempt = 0u; attempt < 2u; ++attempt)
    {
        status = flash_drv_erase_unit(block * info->block_size);
        if (status != FLASH_STATUS_OK)
        {
            FLASH_LOG_E("bbm prog erase fail pba=%lu attempt=%lu status=%d",
                           (unsigned long)block,
                           (unsigned long)attempt,
                           (int)status);
            continue;
        }

        for (page = 0u; page < pages_per_block; ++page)
        {
            status = flash_drv_prog_page(first_page + page,
                                         &data[page * info->page_size],
                                         info->page_size);
            if (status != FLASH_STATUS_OK)
            {
                FLASH_LOG_E("bbm prog page fail pba=%lu page=%lu attempt=%lu status=%d",
                               (unsigned long)block,
                               (unsigned long)page,
                               (unsigned long)attempt,
                               (int)status);
                break;
            }
        }

        if (status == FLASH_STATUS_OK)
        {
            /* [DEBUG] read-back verify: first 8 bytes of page 0 */
            {
                uint8_t rdbuf[8];
                int32_t vst = flash_drv_read_page(first_page, 0u, rdbuf, sizeof(rdbuf));
                if (vst != FLASH_STATUS_OK)
                {
                    FLASH_LOG_E("bbm prog verify read fail pba=%lu status=%d",
                                   (unsigned long)block, (int)vst);
                }
                else if (memcmp(rdbuf, data, sizeof(rdbuf)) != 0)
                {
                    FLASH_LOG_E("bbm prog MISMATCH pba=%lu page=0 "
                                   "w=[%02x %02x %02x %02x %02x %02x %02x %02x] "
                                   "r=[%02x %02x %02x %02x %02x %02x %02x %02x]",
                                   (unsigned long)block,
                                   (unsigned int)data[0],(unsigned int)data[1],(unsigned int)data[2],(unsigned int)data[3],
                                   (unsigned int)data[4],(unsigned int)data[5],(unsigned int)data[6],(unsigned int)data[7],
                                   (unsigned int)rdbuf[0],(unsigned int)rdbuf[1],(unsigned int)rdbuf[2],(unsigned int)rdbuf[3],
                                   (unsigned int)rdbuf[4],(unsigned int)rdbuf[5],(unsigned int)rdbuf[6],(unsigned int)rdbuf[7]);
                }
            }
            return FLASH_STATUS_OK;
        }
    }

    return status;
}

/**
 * @brief Find one eligible block from the end of a range.
 *
 * @param[in]  start     Inclusive range start (lower bound).
 * @param[in]  end       Exclusive range end (upper bound).
 * @param[in]  exclude   Block index to skip.
 * @param[out] block_out Output found block index.
 *
 * @return FLASH_STATUS_OK when found; otherwise FLASH_STATUS_EFULL/EINVAL.
 */
static int32_t flash_bbm_find_good_block_from_end(uint32_t start, uint32_t end, uint32_t exclude, uint32_t *block_out)
{
    uint32_t block;

    if (block_out == 0)
    {
        return FLASH_STATUS_EINVAL;
    }

    block = end;
    while (block > start)
    {
        --block;
        if ((block != exclude) &&
            (g_flash_nand_bbm_context.block_state[block] == FLASH_BBM_STATE_RESERVED) &&
            (flash_drv_is_bad_block(block) == 0))
        {
            *block_out = block;
            return FLASH_STATUS_OK;
        }
    }

    return FLASH_STATUS_EFULL;
}

/**
 * @brief Count candidate blocks that may hold BBT copies within a range.
 *
 * @param[in] start Inclusive range start.
 * @param[in] end   Exclusive range end.
 * @return Candidate count.
 */
static uint32_t flash_bbm_count_bbt_candidates(uint32_t start, uint32_t end)
{
    uint32_t block;
    uint32_t count;

    count = 0u;
    block = end;
    while (block > start)
    {
        --block;
        if (flash_bbm_can_hold_bbt(block))
        {
            ++count;
        }
    }

    return count;
}

/**
 * @brief Compute the starting block index for BBT searching.
 *
 * @param[in] info Probed flash geometry.
 * @return Start block index for searching.
 */
static uint32_t flash_bbm_bbt_search_start(const flash_info_t *info)
{
    uint32_t block;
    uint32_t good_count;
    uint32_t bad_count;
    if (info == 0)
    {
        return 0u;
    }

    good_count = 0u;
    bad_count = 0u;
    for (block = info->block_count; block-- > 0u; )
    {
        if (flash_drv_is_bad_block(block) > 0)
        {
            ++bad_count;
            continue;
        }
        ++good_count;
        if (good_count == CONFIG_FLASH_BBM_BBT_WINDOW_SIZE)
        {
            return block;
        }
    }
    FLASH_LOG_I("bbt_search_start exhausted: good=%lu bad=%lu total=%lu",
          (unsigned long)good_count,
          (unsigned long)bad_count,
          (unsigned long)info->block_count);
    return 0u;
}

/**
 * @brief Count usable blocks within [start, end).
 *
 * @param[in] start Start block index (inclusive).
 * @param[in] end   End block index (exclusive).
 * @return Usable block count.
 */
static uint32_t flash_bbm_count_good_blocks(uint32_t start, uint32_t end)
{
    uint32_t block;
    uint32_t count;

    count = 0u;
    for (block = start; block < end; ++block)
    {
        if (flash_bbm_is_block_usable(block))
        {
            ++count;
        }
    }

    return count;
}

/**
 * @brief Count free remap blocks in the remap pool.
 *
 * @param None.
 * @return Free remap block count.
 */
static uint32_t flash_bbm_count_free_remap_blocks(void)
{
    uint32_t block;
    uint32_t count;

    count = 0u;
    for (block = g_flash_nand_bbm_context.remap_pool_start;
         block < g_flash_nand_bbm_context.bbt_reserved_start;
         ++block)
    {
        if (flash_bbm_is_pool_block_free(block))
        {
            ++count;
        }
    }

    return count;
}

static uint32_t flash_bbm_count_remap_items(void)
{
    uint32_t logical;
    uint32_t count;

    count = 0u;
    for (logical = 0u; logical < g_flash_nand_bbm_context.logical_block_count; ++logical)
    {
        if ((g_flash_nand_bbm_context.logical_to_physical[logical] != FLASH_BBM_INVALID_BLOCK) &&
            (g_flash_nand_bbm_context.logical_to_physical[logical] != logical))
        {
            ++count;
        }
    }

    return count;
}

static int flash_bbm_is_pool_block_free(uint32_t block)
{
    uint32_t logical;

    if ((block < g_flash_nand_bbm_context.remap_pool_start) ||
        (block >= g_flash_nand_bbm_context.bbt_reserved_start) ||
        (g_flash_nand_bbm_context.block_state[block] != FLASH_BBM_STATE_RESERVED))
    {
        return 0;
    }

    for (logical = 0u; logical < g_flash_nand_bbm_context.logical_block_count; ++logical)
    {
        if (g_flash_nand_bbm_context.logical_to_physical[logical] == block)
        {
            return 0;
        }
    }

    return 1;
}

static void flash_bbm_retire_block(uint32_t block)
{
    int32_t mark_status;

    if ((block < CONFIG_FLASH_BBM_MAX_BLOCKS) &&
        (g_flash_nand_bbm_context.block_state[block] != FLASH_BBM_STATE_FACTORY_BAD) &&
        (g_flash_nand_bbm_context.block_state[block] != FLASH_BBM_STATE_WORN_BAD))
    {
        g_flash_nand_bbm_context.block_state[block] = FLASH_BBM_STATE_WORN_BAD;
        ++g_flash_nand_bbm_context.worn_bad_count;
        FLASH_LOG_I("bbm retire pba=%lu worn_count=%lu",
                       (unsigned long)block,
                       (unsigned long)g_flash_nand_bbm_context.worn_bad_count);
    }

    mark_status = flash_drv_mark_bad_block(block);
    if (mark_status != FLASH_STATUS_OK)
    {
        FLASH_LOG_E("bbm retire mark_bad failed pba=%lu status=%d "
                       "-- block retired in BBM but OOB may still appear good",
                       (unsigned long)block, (int)mark_status);
    }
}

/**
 * @brief Allocate one free remap block from the remap pool.
 *
 * @param[out] block_out Output allocated block index.
 * @return FLASH_STATUS_OK on success; otherwise FLASH_STATUS_EFULL/EINVAL.
 */
static int32_t flash_bbm_alloc_remap_block(uint32_t *block_out)
{
    uint32_t block;

    if (block_out == 0)
    {
        return FLASH_STATUS_EINVAL;
    }

    for (block = g_flash_nand_bbm_context.remap_pool_start;
         block < g_flash_nand_bbm_context.bbt_reserved_start;
         ++block)
    {
        if (!flash_bbm_is_pool_block_free(block))
        {
            continue;
        }

        /* Re-verify the physical block was not marked bad since the BBT
         * was built.  Program-disturb from adjacent blocks can flip the
         * factory marker in the window between init and allocation. */
        {
            int32_t bad = flash_drv_is_bad_block(block);

            if (bad < 0)
            {
                FLASH_LOG_W("bbm alloc remap pba=%lu is_bad error=%d, skip",
                               (unsigned long)block, (int)bad);
                continue;
            }
            if (bad > 0)
            {
                FLASH_LOG_W("bbm alloc remap pba=%lu went bad, retiring",
                               (unsigned long)block);
                flash_bbm_retire_block(block);
                continue;
            }
        }

        *block_out = block;
        ++g_flash_nand_bbm_context.pool_consumed;
        FLASH_LOG_I("bbm alloc remap pba=%lu consumed=%lu",
                       (unsigned long)block,
                       (unsigned long)g_flash_nand_bbm_context.pool_consumed);
        return FLASH_STATUS_OK;
    }

    return FLASH_STATUS_EFULL;
}

/**
 * @brief Check whether a physical block already contains a valid BBT copy.
 *
 * Reads page0 of @p block and verifies magic, total_blocks match, and CRC.
 * Used to avoid overwriting a valid backup BBT copy during replacement selection.
 *
 * @param block Physical block index to check.
 * @return Nonzero when the block holds a valid BBT copy, otherwise zero.
 */
static int flash_bbm_block_has_valid_bbt(uint32_t block)
{
    const flash_info_t *info;
    flash_bbm_disk_header_t header;
    uint8_t *page;
    uint32_t packed_state_size;
    uint32_t state_offset;
    uint32_t data_size;
    uint32_t stored_crc;

    info = flash_drv_get_info();
    page = g_flash_bbm_page_buffer;

    if (flash_bbm_read_block_first_page(block, page) != FLASH_STATUS_OK)
    {
        return 0;
    }

    memcpy(&header, page, sizeof(header));
    if (header.magic != FLASH_BBM_MAGIC)
    {
        return 0;
    }
    if (header.total_blocks != info->block_count)
    {
        return 0;
    }

    packed_state_size = (info->block_count + 3u) / 4u;
    state_offset = sizeof(header) + header.remap_items * sizeof(flash_bbm_disk_remap_entry_t);
    data_size = state_offset + packed_state_size;
    if ((data_size + sizeof(stored_crc)) > info->page_size)
    {
        return 0;
    }

    memcpy(&stored_crc, &page[data_size], sizeof(stored_crc));
    return (flash_bbm_crc32(page, data_size) == stored_crc) ? 1 : 0;
}

static int32_t flash_bbm_find_bbt_replacement(uint32_t exclude_a, uint32_t exclude_b, uint32_t *block_out)
{
    uint32_t block;

    if (block_out == 0)
    {
        return FLASH_STATUS_EINVAL;
    }

    block = flash_drv_get_info()->block_count;
    while (block > g_flash_nand_bbm_context.bbt_reserved_start)
    {
        --block;
        if ((block != exclude_a) &&
            (block != exclude_b) &&
            (g_flash_nand_bbm_context.block_state[block] == FLASH_BBM_STATE_RESERVED) &&
            (flash_drv_is_bad_block(block) == 0) &&
            !flash_bbm_block_has_valid_bbt(block))
        {
            *block_out = block;
            return FLASH_STATUS_OK;
        }
    }

    return FLASH_STATUS_EFULL;
}

/**
 * @brief Read and validate a BBT table from a physical block.
 *
 * On success this fills header fields and loads the mapping/state arrays into
 * the global BBM context.
 *
 * @param[in]  block  Physical block index.
 * @param[out] header Output on-disk header (must not be NULL).
 * @return FLASH_STATUS_OK when valid; otherwise a negative flash_status_t.
 */
static int32_t flash_bbm_read_table_from_block(uint32_t block, flash_bbm_disk_header_t *header)
{
    const flash_info_t *info;
    uint8_t *page;
    uint32_t offset;
    uint32_t packed_state_size;
    uint32_t state_offset;
    uint32_t data_size;
    uint32_t stored_crc;
    uint32_t logical;
    uint32_t entry;
    uint32_t block_index;
    int32_t status;

    info = flash_drv_get_info();
    page = g_flash_bbm_page_buffer;

#if !CONFIG_FLASH_ENABLE_NOR_FLASH
    if (info->page_size > CONFIG_FLASH_MAX_PAGE_SIZE)
#else
    if (info->page_size > sizeof(g_flash_bbm_page_buffer))
#endif
    {
        return FLASH_STATUS_ENOMEM;
    }

    status = flash_bbm_read_block_first_page(block, page);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    memcpy(header, page, sizeof(*header));
    if (header->magic != FLASH_BBM_MAGIC)
    {
        return FLASH_STATUS_ENOTFOUND;
    }
    /*
     * Semantic validation of the on-disk BBT header.  Reject any copy whose
     * geometry is self-contradictory so that corrupt tables never win the
     * "best sequence" selection and never propagate into runtime context.
     *  fix:[Bug4261] and fix:[Bug4263] 
     */
   
    if ((header->version != FLASH_BBM_FORMAT_VERSION) ||
        (header->total_blocks != info->block_count) ||
        (header->pool_start == 0u) ||
        (header->pool_start > info->block_count) ||
        (header->pool_start > CONFIG_FLASH_BBM_MAX_BLOCKS) ||
        (header->pool_size == 0u) ||
        (header->pool_size > CONFIG_FLASH_BBM_MAX_POOL_SIZE) ||
        (header->pool_size > (header->total_blocks - header->pool_start)) ||
        (header->remap_items > CONFIG_FLASH_BBM_MAX_REMAP_ITEMS) ||
        (header->remap_items > header->pool_start) ||
        (header->pool_consumed > header->pool_size))
    {
        return FLASH_STATUS_ENOTFOUND;
    }

    offset = sizeof(*header);
    packed_state_size = (info->block_count + 3u) / 4u;
    state_offset = sizeof(*header) + header->remap_items * sizeof(flash_bbm_disk_remap_entry_t);
    data_size = state_offset + packed_state_size;
    if ((data_size + sizeof(stored_crc)) > info->page_size)
    {
        return FLASH_STATUS_EINVAL;
    }
    memcpy(&stored_crc, &page[data_size], sizeof(stored_crc));
    if (flash_bbm_crc32(page, data_size) != stored_crc)
    {
        return FLASH_STATUS_ENOTFOUND;
    }

    memset(g_flash_nand_bbm_context.logical_to_physical, 0xFF, sizeof(g_flash_nand_bbm_context.logical_to_physical));
    for (logical = 0u; logical < header->pool_start; ++logical)
    {
        g_flash_nand_bbm_context.logical_to_physical[logical] = logical;
    }

    for (entry = 0u; entry < header->remap_items; ++entry)
    {
        flash_bbm_disk_remap_entry_t disk_entry;

        memcpy(&disk_entry,
               &page[offset + entry * sizeof(disk_entry)],
               sizeof(disk_entry));
        if ((disk_entry.logical_block >= header->pool_start) ||
            (disk_entry.physical_block >= info->block_count))
        {
            return FLASH_STATUS_EINVAL;
        }
        g_flash_nand_bbm_context.logical_to_physical[disk_entry.logical_block] =
            disk_entry.physical_block;
    }

    memset(g_flash_nand_bbm_context.block_state, 0, sizeof(g_flash_nand_bbm_context.block_state));
    for (block_index = 0u; block_index < info->block_count; ++block_index)
    {
        uint8_t packed;

        packed = page[state_offset + block_index / 4u];
        g_flash_nand_bbm_context.block_state[block_index] =
            (packed >> ((block_index % 4u) * 2u)) & 0x03u;
    }

    return FLASH_STATUS_OK;
}

/**
 * @brief Serialize current BBM table and program it into @p block.
 *
 * @param[in] block Destination physical block index.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
static int32_t flash_bbm_write_table_to_block(uint32_t block)
{
    const flash_info_t *info;
    uint8_t *page;
    flash_bbm_disk_header_t header;
    uint32_t offset;
    uint32_t logical;
    uint32_t remap_count;
    uint32_t packed_state_size;
    uint32_t state_offset;
    uint32_t data_size;
    uint32_t crc;
    uint32_t block_index;

    info = flash_drv_get_info();
    page = g_flash_bbm_page_buffer;
#if !CONFIG_FLASH_ENABLE_NOR_FLASH
    if (info->page_size > CONFIG_FLASH_MAX_PAGE_SIZE)
#else
    if (info->page_size > sizeof(g_flash_bbm_page_buffer))
#endif
    {
        return FLASH_STATUS_ENOMEM;
    }

    packed_state_size = (info->block_count + 3u) / 4u;
    if ((sizeof(header) + packed_state_size + sizeof(crc)) > info->page_size)
    {
        return FLASH_STATUS_ENOMEM;
    }

    remap_count = 0u;
    for (logical = 0u; logical < g_flash_nand_bbm_context.logical_block_count; ++logical)
    {
        if (g_flash_nand_bbm_context.logical_to_physical[logical] != logical)
        {
            ++remap_count;
        }
    }

    if ((remap_count > CONFIG_FLASH_BBM_MAX_REMAP_ITEMS) ||
        ((sizeof(header) + (remap_count * sizeof(flash_bbm_disk_remap_entry_t)) +
          packed_state_size + sizeof(crc)) > info->page_size))
    {
        return FLASH_STATUS_ENOMEM;
    }

    memset(&header, 0, sizeof(header));
    header.magic = FLASH_BBM_MAGIC;
    header.version = FLASH_BBM_FORMAT_VERSION;
    header.remap_items = (uint16_t)remap_count;
    header.total_blocks = info->block_count;
    header.sequence = g_flash_nand_bbm_context.sequence;
    header.pool_start = g_flash_nand_bbm_context.remap_pool_start;
    header.pool_size = (uint16_t)g_flash_nand_bbm_context.remap_pool_count;
    if (g_flash_nand_bbm_context.pool_consumed > 0xFFFFu)
    {
        return FLASH_STATUS_ENOMEM;
    }
    header.pool_consumed = (uint16_t)g_flash_nand_bbm_context.pool_consumed;

    memset(page, 0xFF, info->page_size);

    offset = sizeof(header);
    memcpy(page, &header, sizeof(header));
    for (logical = 0u; logical < g_flash_nand_bbm_context.logical_block_count; ++logical)
    {
        if (g_flash_nand_bbm_context.logical_to_physical[logical] != logical)
        {
            flash_bbm_disk_remap_entry_t disk_entry;

            disk_entry.logical_block = (uint16_t)logical;
            disk_entry.physical_block = (uint16_t)g_flash_nand_bbm_context.logical_to_physical[logical];
            memcpy(&page[offset], &disk_entry, sizeof(disk_entry));
            offset += sizeof(disk_entry);
        }
    }

    state_offset = sizeof(header) + remap_count * sizeof(flash_bbm_disk_remap_entry_t);
    memset(&page[state_offset], 0, packed_state_size);
    for (block_index = 0u; block_index < info->block_count; ++block_index)
    {
        page[state_offset + block_index / 4u] |=
            (uint8_t)((g_flash_nand_bbm_context.block_state[block_index] & 0x03u) <<
                      ((block_index % 4u) * 2u));
    }

    data_size = state_offset + packed_state_size;
    crc = flash_bbm_crc32(page, data_size);
    memcpy(&page[data_size], &crc, sizeof(crc));

    return flash_bbm_prog_physical_first_page(block, page);
}

/**
 * @brief Persist the BBM table into primary and mirror blocks.
 *
 * This increments the sequence and tries to write both copies, relocating a
 * copy when the target block becomes worn bad.
 *
 * @param None.
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
static int32_t flash_bbm_persist_table(void)
{
    uint32_t old_sequence;
    uint32_t old_primary;
    uint32_t old_mirror;
    uint32_t primary_block;
    uint32_t mirror_block;
    int32_t status;

    old_sequence = g_flash_nand_bbm_context.sequence;
    old_primary = g_flash_nand_bbm_context.primary_block;
    old_mirror = g_flash_nand_bbm_context.mirror_block;
    ++g_flash_nand_bbm_context.sequence;
    primary_block = old_primary;
    mirror_block = old_mirror;

    FLASH_LOG_I("bbm persist seq=%lu primary=%lu mirror=%lu remap=%lu free=%lu",
                   (unsigned long)g_flash_nand_bbm_context.sequence,
                   (unsigned long)primary_block,
                   (unsigned long)mirror_block,
                   (unsigned long)flash_bbm_count_remap_items(),
                   (unsigned long)g_flash_nand_bbm_context.free_remap_count);

    /* Repair invalid BBT block pointers before attempting writes.
     * When a previous persist failure retired a block and no replacement was
     * available at that time, the rollback leaves the pointer as INVALID.
     * Attempt repair here so the system can recover once blocks are free. */
    if (!flash_bbm_is_valid_pba(primary_block))
    {
        if (flash_bbm_find_bbt_replacement(FLASH_BBM_INVALID_BLOCK, mirror_block,
                                           &primary_block) == FLASH_STATUS_OK)
        {
            g_flash_nand_bbm_context.primary_block = primary_block;
            old_primary = primary_block;
            FLASH_LOG_W("bbm persist repaired primary, new pba=%lu",
                           (unsigned long)primary_block);
        }
        else
        {
            FLASH_LOG_W("bbm persist primary invalid, no replacement available");
        }
    }
    if (!flash_bbm_is_valid_pba(mirror_block))
    {
        if (flash_bbm_find_bbt_replacement(primary_block, FLASH_BBM_INVALID_BLOCK,
                                           &mirror_block) == FLASH_STATUS_OK)
        {
            g_flash_nand_bbm_context.mirror_block = mirror_block;
            old_mirror = mirror_block;
            FLASH_LOG_W("bbm persist repaired mirror, new pba=%lu",
                           (unsigned long)mirror_block);
        }
        else
        {
            FLASH_LOG_W("bbm persist mirror invalid, no replacement available");
        }
    }

    /* If mirror is the only valid copy, promote it to primary.
     * The BBT payload is identical regardless of which physical block
     * hosts it, so a single valid copy can always serve as primary. */
    if (!flash_bbm_is_valid_pba(primary_block) &&
         flash_bbm_is_valid_pba(mirror_block))
    {
        primary_block = mirror_block;
        mirror_block = FLASH_BBM_INVALID_BLOCK;
        old_primary = primary_block;
        old_mirror = FLASH_BBM_INVALID_BLOCK;
        FLASH_LOG_W("bbm persist mirror promoted to primary pba=%lu",
                       (unsigned long)primary_block);
    }

    /* If both copies are still invalid after repair, we cannot persist. */
    if (!flash_bbm_is_valid_pba(primary_block) &&
        !flash_bbm_is_valid_pba(mirror_block))
    {
        FLASH_LOG_E("bbm persist both copies invalid, cannot persist");
        g_flash_nand_bbm_context.sequence = old_sequence;
        return FLASH_STATUS_EFULL;
    }

    status = flash_bbm_write_table_to_block(primary_block);
    if (status != FLASH_STATUS_OK)
    {
        FLASH_LOG_E("bbm persist primary fail pba=%lu status=%d",
                       (unsigned long)primary_block, (int)status);
        flash_bbm_retire_block(primary_block);
        status = flash_bbm_find_bbt_replacement(primary_block, mirror_block, &primary_block);
        if (status != FLASH_STATUS_OK)
        {
            flash_bbm_rollback_persist(old_sequence, old_primary, old_mirror);
            return status;
        }
        g_flash_nand_bbm_context.primary_block = primary_block;
        status = flash_bbm_write_table_to_block(primary_block);
        if (status != FLASH_STATUS_OK)
        {
            FLASH_LOG_E("bbm persist new primary fail pba=%lu status=%d",
                           (unsigned long)primary_block, (int)status);
            flash_bbm_retire_block(primary_block);
            flash_bbm_rollback_persist(old_sequence, old_primary, old_mirror);
            return status;
        }
    }

    g_flash_nand_bbm_context.primary_block = primary_block;

    /* Write mirror only when a valid block is assigned.
     * Degraded single-copy operation is acceptable: the BBT payload is
     * identical on primary and mirror, so one valid copy is sufficient. */
    if (flash_bbm_is_valid_pba(mirror_block))
    {
        status = flash_bbm_write_table_to_block(mirror_block);
        if (status != FLASH_STATUS_OK)
        {
            FLASH_LOG_E("bbm persist mirror fail pba=%lu status=%d",
                           (unsigned long)mirror_block, (int)status);
            flash_bbm_retire_block(mirror_block);
            status = flash_bbm_find_bbt_replacement(primary_block, mirror_block, &mirror_block);
            if (status != FLASH_STATUS_OK)
            {
                flash_bbm_rollback_persist(old_sequence, old_primary, old_mirror);
                return status;
            }
            g_flash_nand_bbm_context.mirror_block = mirror_block;
            status = flash_bbm_write_table_to_block(primary_block);
            if (status != FLASH_STATUS_OK)
            {
                FLASH_LOG_E("bbm persist primary retry fail pba=%lu status=%d",
                               (unsigned long)primary_block, (int)status);
                flash_bbm_retire_block(primary_block);
                flash_bbm_rollback_persist(old_sequence, old_primary, old_mirror);
                return status;
            }
            status = flash_bbm_write_table_to_block(mirror_block);
            if (status != FLASH_STATUS_OK)
            {
                FLASH_LOG_E("bbm persist new mirror fail pba=%lu status=%d",
                               (unsigned long)mirror_block, (int)status);
                flash_bbm_retire_block(mirror_block);
                flash_bbm_rollback_persist(old_sequence, old_primary, old_mirror);
                return status;
            }
        }
    }
    else
    {
        FLASH_LOG_W("bbm persist mirror invalid, operating with single copy");
        status = FLASH_STATUS_OK;
    }

    g_flash_nand_bbm_context.primary_block = primary_block;
    g_flash_nand_bbm_context.mirror_block = mirror_block;

    g_flash_nand_bbm_context.free_remap_count = flash_bbm_count_free_remap_blocks();
    flash_bbm_sync_params();
    //status = flash_sync_dram_cache_lut();
    //if (status != FLASH_STATUS_OK)
    //{
        //FLASH_LOG_E("bbm persist dramcache sync failed status=%d", (int)status);
        //return status;
    //}

    FLASH_LOG_I("bbm persist ok seq=%lu primary=%lu mirror=%lu free=%lu",
                   (unsigned long)g_flash_nand_bbm_context.sequence,
                   (unsigned long)g_flash_nand_bbm_context.primary_block,
                   (unsigned long)g_flash_nand_bbm_context.mirror_block,
                   (unsigned long)g_flash_nand_bbm_context.free_remap_count);
    return FLASH_STATUS_OK;
}

/**
 * @brief Scan candidate blocks and load the best (highest sequence) existing BBT.
 *
 * @param None.
 * @return FLASH_STATUS_OK on success; otherwise FLASH_STATUS_ENOTFOUND or error.
 */
static int32_t flash_bbm_load_existing_table(void)
{
    const flash_info_t *info;
    flash_bbm_disk_header_t best_header;
    flash_bbm_disk_header_t candidate_header;
    uint32_t block;
    uint32_t best_block;
    uint32_t mirror_block;
    uint32_t best_copy_count;
    int found;

    info = flash_drv_get_info();
    memset(&best_header, 0, sizeof(best_header));
    memset(g_flash_bbm_best_map, 0, sizeof(g_flash_bbm_best_map));
    memset(g_flash_bbm_best_state, 0, sizeof(g_flash_bbm_best_state));
    best_block = FLASH_BBM_INVALID_BLOCK;
    mirror_block = FLASH_BBM_INVALID_BLOCK;
    best_copy_count = 0u;
    found = 0;

    for (block = info->block_count; block-- > flash_bbm_bbt_search_start(info); )
    {
        if (flash_drv_is_bad_block(block) > 0)
        {
            continue;
        }

        if (flash_bbm_read_table_from_block(block, &candidate_header) == FLASH_STATUS_OK)
        {
            if (!found || ((int32_t)(candidate_header.sequence - best_header.sequence) > 0))
            {
                found = 1;
                best_header = candidate_header;
                best_block = block;
                mirror_block = FLASH_BBM_INVALID_BLOCK;
                best_copy_count = 1u;
                memcpy(g_flash_bbm_best_map,
                       g_flash_nand_bbm_context.logical_to_physical,
                       candidate_header.pool_start * sizeof(uint32_t));
                memcpy(g_flash_bbm_best_state, g_flash_nand_bbm_context.block_state, info->block_count);
            }
            else if (candidate_header.sequence == best_header.sequence)
            {
                if ((best_copy_count < FLASH_BBM_COPY_COUNT) &&
                    (block != best_block) &&
                    (mirror_block == FLASH_BBM_INVALID_BLOCK))
                {
                    mirror_block = block;
                }
                ++best_copy_count;
            }
        }
    }

    if (!found)
    {
        FLASH_LOG_I("bbm load existing not found");
        return FLASH_STATUS_ENOTFOUND;
    }

    g_flash_nand_bbm_context.logical_block_count = best_header.pool_start;
    g_flash_nand_bbm_context.remap_pool_start = best_header.pool_start;
    g_flash_nand_bbm_context.remap_pool_count = best_header.pool_size;
    g_flash_nand_bbm_context.bbt_reserved_start = flash_bbm_bbt_search_start(info);
    g_flash_nand_bbm_context.spare_search_start = flash_bbm_bbt_search_start(info);
    g_flash_nand_bbm_context.primary_block = best_block;
    g_flash_nand_bbm_context.sequence = best_header.sequence;
    memcpy(g_flash_nand_bbm_context.logical_to_physical,
           g_flash_bbm_best_map,
           best_header.pool_start * sizeof(uint32_t));
    memcpy(g_flash_nand_bbm_context.block_state, g_flash_bbm_best_state, info->block_count);
    if (mirror_block != FLASH_BBM_INVALID_BLOCK)
    {
        g_flash_nand_bbm_context.mirror_block = mirror_block;
    }
    else if (flash_bbm_find_bbt_replacement(g_flash_nand_bbm_context.primary_block,
                                            FLASH_BBM_INVALID_BLOCK,
                                            &g_flash_nand_bbm_context.mirror_block) != FLASH_STATUS_OK)
    {
        FLASH_LOG_W("BBM load_existing: cannot find mirror slot, rebuilding table");
        return FLASH_STATUS_ENOTFOUND;
    }
    g_flash_nand_bbm_context.free_remap_count = flash_bbm_count_free_remap_blocks();
    if ((best_header.pool_consumed > g_flash_nand_bbm_context.remap_pool_count) ||
        (best_header.pool_consumed !=
         (g_flash_nand_bbm_context.remap_pool_count - g_flash_nand_bbm_context.free_remap_count)))
    {
        return FLASH_STATUS_EIO;
    }
    g_flash_nand_bbm_context.pool_consumed = best_header.pool_consumed;

    if (flash_bbm_validate_factory_marks() != FLASH_STATUS_OK)
    {
        FLASH_LOG_W("BBM load_existing: factory marks changed, rebuilding table");
        FLASH_LOG_W("bbm load existing factory mark mismatch, rebuild");
        return FLASH_STATUS_ENOTFOUND;
    }

    g_flash_nand_bbm_context.factory_bad_count = 0u;
    g_flash_nand_bbm_context.worn_bad_count = 0u;
    for (block = 0u; block < info->block_count; ++block)
    {
        if (g_flash_nand_bbm_context.block_state[block] == FLASH_BBM_STATE_FACTORY_BAD)
        {
            ++g_flash_nand_bbm_context.factory_bad_count;
        }
        else if (g_flash_nand_bbm_context.block_state[block] == FLASH_BBM_STATE_WORN_BAD)
        {
            ++g_flash_nand_bbm_context.worn_bad_count;
        }
    }

    if (best_copy_count < FLASH_BBM_COPY_COUNT)
    {
        return flash_bbm_persist_table();
    }

    return FLASH_STATUS_OK;
}

static int32_t flash_bbm_validate_factory_marks(void)
{
    const flash_info_t *info;
    uint32_t block;
    int32_t status;

    info = flash_drv_get_info();
    if (info == 0)
    {
        return FLASH_STATUS_EPERM;
    }

    for (block = 0u; block < info->block_count; ++block)
    {
        uint8_t state;
        int raw_bad;
        int bbm_factory_bad;

        if (block < FLASH_BBM_RESERVED_BOOT_BLOCKS)
        {
            /* Boot region blocks are never factory-bad-marked; their OOB
             * markers must not force a table rebuild. */
            continue;
        }

        status = flash_drv_is_bad_block(block);
        if (status < 0)
        {
            return status;
        }
        raw_bad = (status > 0) ? 1 : 0;

        state = g_flash_nand_bbm_context.block_state[block];

        /* WORN_BAD blocks are runtime-retired; their OOB marker is a
         * best-effort write that may or may not have succeeded.  A
         * mismatch for these blocks must never force a table rebuild. */
        if (state == FLASH_BBM_STATE_WORN_BAD)
        {
            continue;
        }

        /* Only FACTORY_BAD blocks must match the raw OOB factory marker.
         * If a block that BBM considers factory-bad has been erased (OOB
         * restored to 0xFF), or a block that was good now shows a factory
         * defect marker, the on-flash reality has changed and we must
         * rebuild. */
        bbm_factory_bad = (state == FLASH_BBM_STATE_FACTORY_BAD) ? 1 : 0;
        if (raw_bad != bbm_factory_bad)
        {
            FLASH_LOG_W("BBM validate: block %lu state=%u raw_bad=%u bbm_factory_bad=%u",
                  (unsigned long)block,
                  (unsigned int)state,
                  (unsigned int)raw_bad,
                  (unsigned int)bbm_factory_bad);
            return FLASH_STATUS_ENOTFOUND;
        }
    }

    return FLASH_STATUS_OK;
}

/**
 * @brief Build a new BBM table when no valid on-flash table is found.
 *
 * This initializes the block state, builds the initial logical-to-physical map,
 * reserves BBT copies near the end of flash, and persists the initial table.
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
static int32_t flash_bbm_build_new_table(void)
{
    const flash_info_t *info;
    uint32_t required_pool;
    uint32_t block;
    uint32_t logical;
    int32_t status;

    info = flash_drv_get_info();
    if (info->block_count > CONFIG_FLASH_BBM_MAX_BLOCKS)
    {
        return FLASH_STATUS_ENOMEM;
    }

    if ((FLASH_BBM_COPY_COUNT < 2u) ||
        (CONFIG_FLASH_BBM_BBT_WINDOW_SIZE >= info->block_count))
    {
        return FLASH_STATUS_EINVAL;
    }

    g_flash_nand_bbm_context.spare_search_start = flash_bbm_bbt_search_start(info);

    FLASH_LOG_I("BBM build scan start blocks=%lu",
          (unsigned long)info->block_count);
    FLASH_LOG_I("bbm build scan blocks=%lu spare_start=%lu",
                   (unsigned long)info->block_count,
                   (unsigned long)g_flash_nand_bbm_context.spare_search_start);

    g_flash_nand_bbm_context.factory_bad_count = 0u;
    g_flash_nand_bbm_context.worn_bad_count = 0u;
    for (block = 0u; block < info->block_count; ++block)
    {
        if ((block & 0xFFu) == 0u)
        {
            FLASH_LOG_D("BBM build_new: checking block %lu/%lu", (unsigned long)block, (unsigned long)info->block_count);
        }
        if (block < FLASH_BBM_RESERVED_BOOT_BLOCKS)
        {
            /* Boot region: never factory-bad-marked, matching the legacy HAL
             * whose bad-block scan starts at block 4. */
            g_flash_nand_bbm_context.block_state[block] = FLASH_BBM_STATE_GOOD;
            continue;
        }
        status = flash_drv_is_bad_block(block);
        if (status < 0)
        {
            return status;
        }

        if (status > 0)
        {
            g_flash_nand_bbm_context.block_state[block] = FLASH_BBM_STATE_FACTORY_BAD;
            ++g_flash_nand_bbm_context.factory_bad_count;
            FLASH_LOG_I("bbm factory bad pba=%lu count=%lu",
                           (unsigned long)block,
                           (unsigned long)g_flash_nand_bbm_context.factory_bad_count);
        }
        else
        {
            g_flash_nand_bbm_context.block_state[block] = FLASH_BBM_STATE_GOOD;
        }
    }

    required_pool = g_flash_nand_bbm_context.factory_bad_count;
    if (required_pool < g_flash_nand_bbm_context.remap_pool_min)
    {
        required_pool = g_flash_nand_bbm_context.remap_pool_min;
    }
    if (required_pool > CONFIG_FLASH_BBM_MAX_POOL_SIZE)
    {
        return FLASH_STATUS_EFULL;
    }
    g_flash_nand_bbm_context.remap_pool_count = required_pool;
    g_flash_nand_bbm_context.bbt_reserved_start = g_flash_nand_bbm_context.spare_search_start;
    FLASH_LOG_I("bbm build pool required=%lu factory=%lu",
                   (unsigned long)required_pool,
                   (unsigned long)g_flash_nand_bbm_context.factory_bad_count);
    for (block = g_flash_nand_bbm_context.bbt_reserved_start; block < info->block_count; ++block)
    {
        if (g_flash_nand_bbm_context.block_state[block] == FLASH_BBM_STATE_GOOD)
        {
            g_flash_nand_bbm_context.block_state[block] = FLASH_BBM_STATE_RESERVED;
        }
    }
    if (flash_bbm_count_bbt_candidates(g_flash_nand_bbm_context.bbt_reserved_start,
                                       info->block_count) < FLASH_BBM_COPY_COUNT)
    {
        return FLASH_STATUS_EFULL;
    }

    g_flash_nand_bbm_context.remap_pool_start = g_flash_nand_bbm_context.bbt_reserved_start;
    while ((g_flash_nand_bbm_context.remap_pool_start > 0u) &&
           (flash_bbm_count_good_blocks(g_flash_nand_bbm_context.remap_pool_start,
                                        g_flash_nand_bbm_context.bbt_reserved_start) < required_pool))
    {
        --g_flash_nand_bbm_context.remap_pool_start;
    }

    if (flash_bbm_count_good_blocks(g_flash_nand_bbm_context.remap_pool_start,
                                    g_flash_nand_bbm_context.bbt_reserved_start) < required_pool)
    {
        return FLASH_STATUS_EFULL;
    }
    for (block = g_flash_nand_bbm_context.remap_pool_start;
         block < g_flash_nand_bbm_context.bbt_reserved_start;
         ++block)
    {
        if (g_flash_nand_bbm_context.block_state[block] == FLASH_BBM_STATE_GOOD)
        {
            g_flash_nand_bbm_context.block_state[block] = FLASH_BBM_STATE_RESERVED;
        }
    }
    g_flash_nand_bbm_context.logical_block_count = g_flash_nand_bbm_context.remap_pool_start;
    g_flash_nand_bbm_context.pool_consumed = 0u;
    FLASH_LOG_I("bbm build layout logical_blocks=%lu pool=[%lu,%lu) bbt=[%lu,%lu)",
                   (unsigned long)g_flash_nand_bbm_context.logical_block_count,
                   (unsigned long)g_flash_nand_bbm_context.remap_pool_start,
                   (unsigned long)g_flash_nand_bbm_context.bbt_reserved_start,
                   (unsigned long)g_flash_nand_bbm_context.bbt_reserved_start,
                   (unsigned long)info->block_count);

    /* Clear old logical_to_physical mappings that load_existing_table may have
     * left behind, otherwise is_pool_block_free will see stale pool-block
     * references and falsely report EFULL. */
    memset(g_flash_nand_bbm_context.logical_to_physical, 0xFF,
           g_flash_nand_bbm_context.logical_block_count * sizeof(uint32_t));

    for (logical = 0u; logical < g_flash_nand_bbm_context.logical_block_count; ++logical)
    {
        if (g_flash_nand_bbm_context.block_state[logical] == FLASH_BBM_STATE_GOOD)
        {
            g_flash_nand_bbm_context.logical_to_physical[logical] = logical;
        }
        else
        {
            status = flash_bbm_alloc_remap_block(&g_flash_nand_bbm_context.logical_to_physical[logical]);
            if (status != FLASH_STATUS_OK)
            {
                return status;
            }
            FLASH_LOG_I("bbm initial remap lba=%lu pba=%lu",
                           (unsigned long)logical,
                           (unsigned long)g_flash_nand_bbm_context.logical_to_physical[logical]);
        }
    }

    status = flash_bbm_find_good_block_from_end(g_flash_nand_bbm_context.bbt_reserved_start,
                                                info->block_count,
                                                FLASH_BBM_INVALID_BLOCK,
                                                &g_flash_nand_bbm_context.primary_block);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    status = flash_bbm_find_good_block_from_end(g_flash_nand_bbm_context.bbt_reserved_start,
                                                info->block_count,
                                                g_flash_nand_bbm_context.primary_block,
                                                &g_flash_nand_bbm_context.mirror_block);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }

    g_flash_nand_bbm_context.sequence = 0u;
    FLASH_LOG_I("bbm build bbt primary=%lu mirror=%lu",
                   (unsigned long)g_flash_nand_bbm_context.primary_block,
                   (unsigned long)g_flash_nand_bbm_context.mirror_block);
    return flash_bbm_persist_table();
}

static int32_t flash_bbm_set_mapping_after_write(uint32_t logical_block,
                                                 uint32_t failed_physical,
                                                 const uint8_t *block_data)
{
    uint32_t replacement;
    uint32_t old_pba;
    int32_t status;

    flash_bbm_retire_block(failed_physical);
    FLASH_LOG_I("bbm remap write lba=%lu failed_pba=%lu",
                   (unsigned long)logical_block,
                   (unsigned long)failed_physical);
    for (;;)
    {
        status = flash_bbm_alloc_remap_block(&replacement);
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        status = flash_bbm_prog_physical_block(replacement, block_data);
        if (status == FLASH_STATUS_OK)
        {
            old_pba = g_flash_nand_bbm_context.logical_to_physical[logical_block];
            g_flash_nand_bbm_context.logical_to_physical[logical_block] = replacement;
            FLASH_LOG_I("bbm remap write ok lba=%lu new_pba=%lu",
                           (unsigned long)logical_block,
                           (unsigned long)replacement);
            status = flash_bbm_persist_table();
            if (status != FLASH_STATUS_OK)
            {
                g_flash_nand_bbm_context.logical_to_physical[logical_block] = old_pba;
                FLASH_LOG_E("bbm remap write persist fail lba=%lu rollback to pba=%lu",
                               (unsigned long)logical_block,
                               (unsigned long)old_pba);
            }
            return status;
        }

        FLASH_LOG_E("bbm remap write replacement fail pba=%lu status=%d",
                       (unsigned long)replacement, (int)status);
        flash_bbm_retire_block(replacement);
    }
}

static int32_t flash_bbm_set_mapping_after_erase(uint32_t logical_block, uint32_t failed_physical)
{
    const flash_info_t *info;
    uint32_t replacement;
    uint32_t old_pba;
    uint32_t attempt;
    int32_t status;

    info = flash_drv_get_info();
    if (info == 0)
    {
        return FLASH_STATUS_EPERM;
    }

    flash_bbm_retire_block(failed_physical);
    FLASH_LOG_I("bbm remap erase lba=%lu failed_pba=%lu",
                   (unsigned long)logical_block,
                   (unsigned long)failed_physical);
    for (;;)
    {
        status = flash_bbm_alloc_remap_block(&replacement);
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        for (attempt = 0u; attempt < 2u; ++attempt)
        {
            status = flash_drv_erase_unit(replacement * info->block_size);
            if (status == FLASH_STATUS_OK)
            {
                break;
            }
        }

        if (status == FLASH_STATUS_OK)
        {
            old_pba = g_flash_nand_bbm_context.logical_to_physical[logical_block];
            g_flash_nand_bbm_context.logical_to_physical[logical_block] = replacement;
            FLASH_LOG_I("bbm remap erase ok lba=%lu new_pba=%lu",
                           (unsigned long)logical_block,
                           (unsigned long)replacement);
            status = flash_bbm_persist_table();
            if (status != FLASH_STATUS_OK)
            {
                g_flash_nand_bbm_context.logical_to_physical[logical_block] = old_pba;
                FLASH_LOG_E("bbm remap erase persist fail lba=%lu rollback to pba=%lu",
                               (unsigned long)logical_block,
                               (unsigned long)old_pba);
            }
            return status;
        }

        FLASH_LOG_E("bbm remap erase replacement fail pba=%lu status=%d",
                       (unsigned long)replacement, (int)status);
        flash_bbm_retire_block(replacement);
    }
}

/**
 * @brief Rewrite one logical block, remapping if the underlying physical block fails.
 *
 * @param[in] logical_block Logical block index to rewrite.
 * @param[in] block_data    Source buffer of one full block (block_size bytes).
 *
 * @return FLASH_STATUS_OK on success; otherwise a negative flash_status_t.
 */
static int32_t flash_bbm_rewrite_logical_block(uint32_t logical_block, const uint8_t *block_data)
{
    uint32_t physical;
    int32_t status;

    physical = g_flash_nand_bbm_context.logical_to_physical[logical_block];
    //fix：4262,check physical_block is valid block
    if (!flash_bbm_is_valid_pba(physical))
    {
        return FLASH_STATUS_EINVAL;
    }
    FLASH_LOG_I("bbm rewrite logical lba=%lu pba=%lu",
                   (unsigned long)logical_block,
                   (unsigned long)physical);
    status = flash_bbm_prog_physical_block(physical, block_data);
    if (status == FLASH_STATUS_OK)
    {
        return FLASH_STATUS_OK;
    }

    FLASH_LOG_E("bbm rewrite fail lba=%lu pba=%lu status=%d",
                   (unsigned long)logical_block,
                   (unsigned long)physical,
                   (int)status);
    return flash_bbm_set_mapping_after_write(logical_block, physical, block_data);
}

static int32_t flash_bbm_erase_logical_block(uint32_t logical_block)
{
    const flash_info_t *info;
    uint32_t physical;
    uint32_t attempt;
    int32_t status;

    info = flash_drv_get_info();
    if ((info == 0) || (logical_block >= g_flash_nand_bbm_context.logical_block_count))
    {
        return FLASH_STATUS_EINVAL;
    }

    physical = g_flash_nand_bbm_context.logical_to_physical[logical_block];
    //fix：4262,check physical_block is valid block
    if (!flash_bbm_is_valid_pba(physical))
    {
        return FLASH_STATUS_EINVAL;
    }
    FLASH_LOG_I("bbm erase logical lba=%lu pba=%lu addr=0x%08lx",
                   (unsigned long)logical_block,
                   (unsigned long)physical,
                   (unsigned long)(physical * info->block_size));

    for (attempt = 0u; attempt < 2u; ++attempt)
    {
        status = flash_drv_erase_unit(physical * info->block_size);
        if (status == FLASH_STATUS_OK)
        {
            return FLASH_STATUS_OK;
        }
    }

    FLASH_LOG_E("bbm erase fail lba=%lu pba=%lu status=%d",
                   (unsigned long)logical_block,
                   (unsigned long)physical,
                   (int)status);
    return flash_bbm_set_mapping_after_erase(logical_block, physical);
}

/**
 * @brief Synchronize exported BBM parameters and debug snapshot from internal context.
 *
 * @param None.
 * @return None.
 */
static void flash_bbm_sync_params(void)
{
    memset(&g_flash_nand_bbm_params, 0, sizeof(g_flash_nand_bbm_params));
    g_flash_nand_bbm_params.logical_capacity = g_flash_nand_bbm_context.logical_capacity;
    g_flash_nand_bbm_params.logical_block_count = g_flash_nand_bbm_context.logical_block_count;
    g_flash_nand_bbm_params.remap_pool_start = g_flash_nand_bbm_context.remap_pool_start;
    g_flash_nand_bbm_params.remap_pool_count = g_flash_nand_bbm_context.remap_pool_count;
    g_flash_nand_bbm_params.free_remap_count = g_flash_nand_bbm_context.free_remap_count;
    g_flash_nand_bbm_params.factory_bad_count = g_flash_nand_bbm_context.factory_bad_count;
    g_flash_nand_bbm_params.worn_bad_count = g_flash_nand_bbm_context.worn_bad_count;
    memset(&g_flash_nand_bbm_debug, 0, sizeof(g_flash_nand_bbm_debug));
    g_flash_nand_bbm_debug.bbt_block[0] = g_flash_nand_bbm_context.primary_block;
    g_flash_nand_bbm_debug.bbt_block[1] = g_flash_nand_bbm_context.mirror_block;
    g_flash_nand_bbm_debug.pool_start = g_flash_nand_bbm_context.remap_pool_start;
    g_flash_nand_bbm_debug.pool_size = g_flash_nand_bbm_context.remap_pool_count;
    g_flash_nand_bbm_debug.pool_free_count = g_flash_nand_bbm_context.free_remap_count;
    g_flash_nand_bbm_debug.pool_consumed = g_flash_nand_bbm_context.pool_consumed;
    g_flash_nand_bbm_debug.remap_items = flash_bbm_count_remap_items();
    g_flash_nand_bbm_debug.factory_bad_count = g_flash_nand_bbm_context.factory_bad_count;
    g_flash_nand_bbm_debug.worn_bad_count = g_flash_nand_bbm_context.worn_bad_count;
    g_flash_nand_bbm_debug.bbt_primary_block = g_flash_nand_bbm_context.primary_block;
    g_flash_nand_bbm_debug.bbt_mirror_block = g_flash_nand_bbm_context.mirror_block;
    g_flash_nand_bbm_debug.bbt_sequence = g_flash_nand_bbm_context.sequence;
}


#ifdef CONFIG_FLASH_9005_CFG

/**
 * @brief 遍历全局 BBM 映射，过滤等同映射，组装硬件 LUT 条目。
 *
 * 硬件 LUT 只有 FLASH_DRAM_CACHE_BBM_MAX_ENTRIES 槽：重映射超过容量时，
 * 保留 LBA 升序的前 MAX_ENTRIES 条并打印错误日志，其余重映射仍由软件
 * BBM 维护（这些块的 XIP 读会落到物理块）。
 */
int32_t flash_collect_dram_cache_bbm_entries(flash_dram_cache_bbm_entry_t entries[], uint32_t *entry_cnt)
{
    uint32_t logical;
    uint32_t physical;
    uint32_t count = 0u;
    uint32_t total_remaps = 0u;

    if ((entries == NULL) || (entry_cnt == NULL))
    {
        return FLASH_STATUS_EINVAL;
    }

    for (logical = 0u; logical < g_flash_nand_bbm_context.logical_block_count; ++logical)
    {
        physical = g_flash_nand_bbm_context.logical_to_physical[logical];
        // 等同映射，无需加入硬件�?
        if (physical == logical)
        {
            continue;
        }
        // 非法物理块号校验
        if (physical == FLASH_BBM_INVALID_BLOCK)
        {
            FLASH_LOG_E("dramcache sync invalid map lba=%lu",
                           (unsigned long)logical);
            return FLASH_STATUS_EINVAL;
        }
        ++total_remaps;
        // 超过硬件最大条目容量：只保留前 MAX_ENTRIES 条（LBA 升序），
        // 溢出在循环结束后统一告警
        if (count >= FLASH_DRAM_CACHE_BBM_MAX_ENTRIES)
        {
            continue;
        }

        entries[count].bad_block = logical;
        entries[count].replacement_block = physical;
        ++count;
    }

    if (total_remaps > FLASH_DRAM_CACHE_BBM_MAX_ENTRIES)
    {
        FLASH_LOG_E("dramcache sync remap overflow total=%lu max=%lu dropped=%lu, programming first %lu entries",
                       (unsigned long)total_remaps,
                       (unsigned long)FLASH_DRAM_CACHE_BBM_MAX_ENTRIES,
                       (unsigned long)(total_remaps - FLASH_DRAM_CACHE_BBM_MAX_ENTRIES),
                       (unsigned long)count);
    }

    *entry_cnt = count;
    return FLASH_STATUS_OK;
}
#endif
#endif


