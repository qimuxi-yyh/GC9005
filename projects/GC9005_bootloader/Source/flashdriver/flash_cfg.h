/**
 * @file flash_cfg.h
 * @brief Compile-time configuration for the flash software library.
 */

#ifndef FLASH_CFG_H
#define FLASH_CFG_H

#ifdef CHIP_GC9005
#define CONFIG_FLASH_9005_CFG
#endif

#ifdef CHIP_GC9002
#define CONFIG_FLASH_9002_CFG
#endif
//#define CONFIG_FLASH_9005_CFG
//#define CONFIG_FLASH_9002_CFG




/*************************************************************9005 NOR FLASH***********************************************************************************/

/**
 * @brief Enable NOR flash support.
 *
 * Set to 1 to build the NOR flash support.
 *
 * @attention    This macro is used for 9005 flash algorithm space trimming, trimming NOR flash support.
 */
#ifndef CONFIG_FLASH_ENABLE_NOR_FLASH
#define CONFIG_FLASH_ENABLE_NOR_FLASH 1
#endif

#if !CONFIG_FLASH_ENABLE_NOR_FLASH
/*
 * J-Link limits the flashloader image size, so large scratch buffers must not
 * be exported as ELF BSS sections. They live at fixed HyperRAM addresses after
 * DDR initialization instead.
 */
#ifndef CONFIG_FLASH_HYPERRAM_WORK_BASE
#define CONFIG_FLASH_HYPERRAM_WORK_BASE 0x20310000u
#endif

#ifndef CONFIG_FLASH_HYPERRAM_BBM_CONTEXT_ADDR
#define CONFIG_FLASH_HYPERRAM_BBM_CONTEXT_ADDR       (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x00000u)
#endif
#ifndef CONFIG_FLASH_HYPERRAM_BBM_BEST_MAP_ADDR
#define CONFIG_FLASH_HYPERRAM_BBM_BEST_MAP_ADDR      (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x06000u)
#endif
#ifndef CONFIG_FLASH_HYPERRAM_BBM_BEST_STATE_ADDR
#define CONFIG_FLASH_HYPERRAM_BBM_BEST_STATE_ADDR    (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x0A000u)
#endif
#ifndef CONFIG_FLASH_HYPERRAM_BBM_PAGE_BUFFER_ADDR
#define CONFIG_FLASH_HYPERRAM_BBM_PAGE_BUFFER_ADDR   (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x0B000u)
#endif
#ifndef CONFIG_FLASH_HYPERRAM_DRV_INFO_ADDR
#define CONFIG_FLASH_HYPERRAM_DRV_INFO_ADDR          (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x0C000u)
#endif
#ifndef CONFIG_FLASH_HYPERRAM_DRV_PARAMS_ADDR
#define CONFIG_FLASH_HYPERRAM_DRV_PARAMS_ADDR        (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x0C200u)
#endif
#ifndef CONFIG_FLASH_HYPERRAM_DRV_COPY_PAGE_ADDR
#define CONFIG_FLASH_HYPERRAM_DRV_COPY_PAGE_ADDR     (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x0C400u)
#endif
#ifndef CONFIG_FLASH_HYPERRAM_DRV_STATE_ADDR
#define CONFIG_FLASH_HYPERRAM_DRV_STATE_ADDR         (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x0D400u)
#endif
#ifndef CONFIG_FLASH_HYPERRAM_IF_CONTEXT_ADDR
#define CONFIG_FLASH_HYPERRAM_IF_CONTEXT_ADDR        (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x0D500u)
#endif
#ifndef CONFIG_FLASH_HYPERRAM_IF_STATE_ADDR
#define CONFIG_FLASH_HYPERRAM_IF_STATE_ADDR          (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x0D800u)
#endif
#ifndef CONFIG_FLASH_HYPERRAM_BBM_PARAMS_ADDR
#define CONFIG_FLASH_HYPERRAM_BBM_PARAMS_ADDR        (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x0D900u)
#endif
#ifndef CONFIG_FLASH_HYPERRAM_BBM_DEBUG_ADDR
#define CONFIG_FLASH_HYPERRAM_BBM_DEBUG_ADDR         (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x0DB00u)
#endif
#ifndef CONFIG_FLASH_HYPERRAM_ADAPT_OPS_ADDR
#define CONFIG_FLASH_HYPERRAM_ADAPT_OPS_ADDR         (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x0DD00u)
#endif
#ifndef CONFIG_FLASH_HYPERRAM_RMW_BUFFER_ADDR
#define CONFIG_FLASH_HYPERRAM_RMW_BUFFER_ADDR        (CONFIG_FLASH_HYPERRAM_WORK_BASE + 0x10000u)
#endif
#endif


/*************************************************************9005CFG***********************************************************************************/

#ifdef CONFIG_FLASH_9005_CFG

/*
 * ============================================================================
 * User-facing config knobs �defined BEFORE including flash_common.h so they
 * take priority over flash_common.h's defaults.
 * ============================================================================
 */

/**
 * @brief Enable NAND BBM layer support.
 *
 * Set to 1 to build the BBM layer. When flash type is NAND, BBM is required.
 *
 * @attention This file MUST be included before any header that includes
 *            flash_common.h, so these defines are visible before
 *            flash_common.h's fallback definitions and struct layout.
 */
#ifndef CONFIG_FLASH_ENABLE_BBM
#define CONFIG_FLASH_ENABLE_BBM 1
#endif



/****
 * @brief DRAM cache bad-block LUT writer..
 *
 * Set to 1 Enable this API to configure platform-specific DRAM_CACHE hardware registers.
 * Register settings differ by platform and require separate adaptation; currently only GC9005 is supported.
 *
 */

#ifndef CONFIG_FLASH_DRAM_CACHE
#define CONFIG_FLASH_DRAM_CACHE 1
#endif
/**
 * @brief Enable RMW (Read-Modify-Write) layer support.
 *
 * When enabled, write/erase operations can accept non-aligned ranges while
 * preserving unrelated data inside the logical erase unit.
 *
 * @attention This file MUST be included before any header that includes
 *            flash_common.h (see note above).
 */
#ifndef CONFIG_FLASH_ENABLE_RMW
#define CONFIG_FLASH_ENABLE_RMW 1
#endif



/**
 * @brief Enable SHELL support.
 *
 */
#ifndef CONFIG_FLASH_ENABLE_SHELL
#define CONFIG_FLASH_ENABLE_SHELL 0
#endif

/**
 * @brief RMW writeback mode values.
 *
 * Immediate mode writes each modified erase unit to the lower layer before
 * returning from flash_write(). Deferred mode keeps one dirty erase unit in
 * RAM until a flush boundary is reached.
 */
#ifndef CONFIG_FLASH_RMW_MODE_IMMEDIATE
#define CONFIG_FLASH_RMW_MODE_IMMEDIATE 0
#endif

#ifndef CONFIG_FLASH_RMW_MODE_DEFERRED
#define CONFIG_FLASH_RMW_MODE_DEFERRED 1
#endif

#ifndef CONFIG_FLASH_RMW_MODE
#define CONFIG_FLASH_RMW_MODE 1
#endif

/**
 * @brief Deferred RMW auto-flush timeout driven by flash_tick().
 */
#ifndef CONFIG_FLASH_RMW_AUTO_FLUSH_MS
#define CONFIG_FLASH_RMW_AUTO_FLUSH_MS (200u)
#endif

/**
 * @brief Enable selecting between multiple physical flash chips.
 */
#ifndef CONFIG_FLASH_ENABLE_CHIP_SELECT
#define CONFIG_FLASH_ENABLE_CHIP_SELECT 1
#endif

/**
 * @brief Enable verbose flash operation tracing.
 *
 * When enabled, IF/RMW/DRV layers log flash read/write/erase entry parameters
 * and return values. This is intended for upgrade diagnosis.
 */
#ifndef CONFIG_FLASH_TRACE_OPS
#define CONFIG_FLASH_TRACE_OPS 1
#endif

/**
 * @brief Enable built-in RAM mock backend.
 *
 * When enabled and no external backend is registered, the library will use an
 * in-memory flash simulation for software-only validation.
 * Set to 0 for production builds to save RAM.
 */
#ifndef CONFIG_FLASH_ENABLE_MOCK_BACKEND
#define CONFIG_FLASH_ENABLE_MOCK_BACKEND 0
#endif

/**
 * @brief Maximum page size supported by internal buffers.
 *
 * Must be >= NAND page size when NAND mode is used.
 */
#ifndef CONFIG_FLASH_MAX_PAGE_SIZE
#define CONFIG_FLASH_MAX_PAGE_SIZE 4096u
#endif

/**
 * @brief RMW buffer size in bytes.
 *
 * Must be >= the logical erase size handled directly inside RMW.
 * The upgrade layer has a separate 256 KiB erase-unit buffer for file writes.
 */
#ifndef CONFIG_FLASH_RMW_BUFFER_SIZE
#define CONFIG_FLASH_RMW_BUFFER_SIZE (128u * 1024u)
#endif

/**
 * @brief Number of good erase blocks kept in the bad-block replacement pool.
 */
#ifndef CONFIG_FLASH_BBM_REMAP_POOL_GOOD_BLOCKS
#define CONFIG_FLASH_BBM_REMAP_POOL_GOOD_BLOCKS 16u
#endif

/**
 * @brief Number of tail erase blocks searched for BBT copies and remap pool.
 *
 * This window is fixed so bad blocks in the flash tail do not keep reducing
 * user-visible logical capacity.
 */
#ifndef CONFIG_FLASH_BBM_SPARE_SEARCH_BLOCKS
#define CONFIG_FLASH_BBM_SPARE_SEARCH_BLOCKS 64u
#endif

/**
 * @brief Number of tail good blocks that must remain for BBT placement.
 */
#ifndef CONFIG_FLASH_BBM_BBT_WINDOW_SIZE
#define CONFIG_FLASH_BBM_BBT_WINDOW_SIZE 4u
#endif

/**
 * @brief Maximum number of replacement-pool blocks.
 */
#ifndef CONFIG_FLASH_BBM_MAX_POOL_SIZE
#define CONFIG_FLASH_BBM_MAX_POOL_SIZE CONFIG_FLASH_BBM_MAX_BLOCKS
#endif

/**
 * @brief Maximum number of remap entries in a BBT.
 */
#ifndef CONFIG_FLASH_BBM_MAX_REMAP_ITEMS
#define CONFIG_FLASH_BBM_MAX_REMAP_ITEMS CONFIG_FLASH_BBM_MAX_BLOCKS
#endif

/**
 * @brief Maximum NAND erase blocks tracked by the in-RAM BBT arrays.
 *
 * 4096 blocks covers 512 MiB at 128 KiB/block.
 */
#ifndef CONFIG_FLASH_BBM_MAX_BLOCKS
#define CONFIG_FLASH_BBM_MAX_BLOCKS 4096u
#endif

/*
 * ============================================================================
 * Include common types AFTER the user-facing knobs so the defaults above take
 * priority over flash_common.h's fallback definitions.
 * ============================================================================
 */
#include "flash_common.h"

/*
 * ============================================================================
 * Flash-type-dependent mock defaults — these use FLASH_TYPE_NAND from
 * flash_common.h, so they must come after the include.
 * ============================================================================
 */

/**
 * @brief Mock backend flash type.
 */
#ifndef CONFIG_FLASH_MOCK_TYPE
#define CONFIG_FLASH_MOCK_TYPE FLASH_TYPE_NAND
#endif

/**
 * @brief Mock backend total size in bytes.
 */
#ifndef CONFIG_FLASH_MOCK_TOTAL_SIZE
#define CONFIG_FLASH_MOCK_TOTAL_SIZE (1u * 1024u * 1024u)
#endif

/**
 * @brief Mock backend page size in bytes.
 */
#ifndef CONFIG_FLASH_MOCK_PAGE_SIZE
#if (CONFIG_FLASH_MOCK_TYPE == FLASH_TYPE_NAND)
#define CONFIG_FLASH_MOCK_PAGE_SIZE 2048u
#else
#define CONFIG_FLASH_MOCK_PAGE_SIZE 256u
#endif
#endif

/**
 * @brief Mock backend erase-block size in bytes.
 */
#ifndef CONFIG_FLASH_MOCK_BLOCK_SIZE
#if (CONFIG_FLASH_MOCK_TYPE == FLASH_TYPE_NAND)
#define CONFIG_FLASH_MOCK_BLOCK_SIZE (128u * 1024u)
#else
#define CONFIG_FLASH_MOCK_BLOCK_SIZE 2048u
#endif
#endif

/**
 * @brief Mock backend logical erase size in bytes.
 *
 * This size is used by upper layers as the minimal logical erase unit.
 */
#ifndef CONFIG_FLASH_MOCK_LOGICAL_ERASE_SIZE
#if (CONFIG_FLASH_MOCK_TYPE == FLASH_TYPE_NAND)
#define CONFIG_FLASH_MOCK_LOGICAL_ERASE_SIZE (128u * 1024u)
#else
#define CONFIG_FLASH_MOCK_LOGICAL_ERASE_SIZE 2048u
#endif
#endif

/**
 * @brief Mock backend UUID length in bytes.
 */
#ifndef CONFIG_FLASH_MOCK_UUID_SIZE
#define CONFIG_FLASH_MOCK_UUID_SIZE 16u
#endif

/**
 * @brief Mock backend bad-block count.
 *
 * The mock backend will mark the last N blocks as bad for validation.
 */
#ifndef CONFIG_FLASH_MOCK_BAD_BLOCK_COUNT
#define CONFIG_FLASH_MOCK_BAD_BLOCK_COUNT 2u
#endif


#ifndef FLASH_BOOT_LOG_ENABLE
#define FLASH_BOOT_LOG_ENABLE 1
#endif


#if CONFIG_FLASH_ENABLE_BBM

#ifndef CONFIG_FLASH_BBM_REMAP_POOL_MIN
#ifdef CONFIG_FLASH_BBM_REMAP_POOL_GOOD_BLOCKS
#define CONFIG_FLASH_BBM_REMAP_POOL_MIN CONFIG_FLASH_BBM_REMAP_POOL_GOOD_BLOCKS
#else
#define CONFIG_FLASH_BBM_REMAP_POOL_MIN 16u
#endif
#endif
#endif

/**
 * @brief Enable FLASH_PROGRAM_FIXTURE
 */

#ifndef CONFIG_FLASH_PROGRAM_FIXTURE
#define CONFIG_FLASH_PROGRAM_FIXTURE 0
#endif
#endif


/*************************************************************9002CFG***********************************************************************************/

#ifdef CONFIG_FLASH_9002_CFG
/*
 * ============================================================================
 * User-facing config knobs — defined BEFORE including flash_common.h so they
 * take priority over flash_common.h's defaults.
 * ============================================================================
 */

/**
 * @brief Enable NAND BBM layer support.
 *
 * Set to 1 to build the BBM layer. When flash type is NAND, BBM is required.
 *
 * @attention This file MUST be included before any header that includes
 *            flash_common.h, so these defines are visible before
 *            flash_common.h's fallback definitions and struct layout.
 */
#ifndef CONFIG_FLASH_ENABLE_BBM
#define CONFIG_FLASH_ENABLE_BBM 1
#endif

/**
 * @brief Enable RMW (Read-Modify-Write) layer support.
 *
 * When enabled, write/erase operations can accept non-aligned ranges while
 * preserving unrelated data inside the logical erase unit.
 *
 * @attention This file MUST be included before any header that includes
 *            flash_common.h (see note above).
 */
#ifndef CONFIG_FLASH_ENABLE_RMW
#define CONFIG_FLASH_ENABLE_RMW 1
#endif

/**
 * @brief Enable SHELL support.
 *
 */
#ifndef CONFIG_FLASH_ENABLE_SHELL
#define CONFIG_FLASH_ENABLE_SHELL 0
#endif

/**
 * @brief Enable runtime HAL BBM bypass toggle (flash_hal_bbm_set_bypass).
 *
 * When defined, g_hal_bbm_bypass controls whether bad_block_address_remap()
 * returns the address unchanged (bypass=1) or performs LBA->PBA translation
 * (bypass=0).  Undefined = macro stub, always translated.
 */
#ifndef CONFIG_FLASH_HAL_BBM_BYPASS
#define CONFIG_FLASH_HAL_BBM_BYPASS 0
#endif
/**
 * @brief RMW writeback mode values.
 *
 * Immediate mode writes each modified erase unit to the lower layer before
 * returning from flash_write(). Deferred mode keeps one dirty erase unit in
 * RAM until a flush boundary is reached.
 */
#ifndef CONFIG_FLASH_RMW_MODE_IMMEDIATE
#define CONFIG_FLASH_RMW_MODE_IMMEDIATE 0
#endif

#ifndef CONFIG_FLASH_RMW_MODE_DEFERRED
#define CONFIG_FLASH_RMW_MODE_DEFERRED 1
#endif

#ifndef CONFIG_FLASH_RMW_MODE
#define CONFIG_FLASH_RMW_MODE 1
#endif

/**
 * @brief Deferred RMW auto-flush timeout driven by flash_tick().
 */
#ifndef CONFIG_FLASH_RMW_AUTO_FLUSH_MS
#define CONFIG_FLASH_RMW_AUTO_FLUSH_MS (200u)
#endif

/**
 * @brief Enable selecting between multiple physical flash chips.
 */
#ifndef CONFIG_FLASH_ENABLE_CHIP_SELECT
#define CONFIG_FLASH_ENABLE_CHIP_SELECT 1
#endif

/**
 * @brief Enable verbose flash operation tracing.
 *
 * When enabled, IF/RMW/DRV layers log flash read/write/erase entry parameters
 * and return values. This is intended for upgrade diagnosis.
 */
#ifndef CONFIG_FLASH_TRACE_OPS
#define CONFIG_FLASH_TRACE_OPS 1
#endif

/**
 * @brief Enable built-in RAM mock backend.
 *
 * When enabled and no external backend is registered, the library will use an
 * in-memory flash simulation for software-only validation.
 * Set to 0 for production builds to save RAM.
 */
#ifndef CONFIG_FLASH_ENABLE_MOCK_BACKEND
#define CONFIG_FLASH_ENABLE_MOCK_BACKEND 0
#endif

/**
 * @brief Maximum page size supported by internal buffers.
 *
 * Must be >= NAND page size when NAND mode is used.
 */
#ifndef CONFIG_FLASH_MAX_PAGE_SIZE
#define CONFIG_FLASH_MAX_PAGE_SIZE 4096u
#endif

/**
 * @brief RMW buffer size in bytes.
 *
 * Must be >= the logical erase size handled directly inside RMW.
 * The upgrade layer has a separate 256 KiB erase-unit buffer for file writes.
 */
#ifndef CONFIG_FLASH_RMW_BUFFER_SIZE
#define CONFIG_FLASH_RMW_BUFFER_SIZE (128u * 1024u)
#endif

/**
 * @brief Number of good erase blocks kept in the bad-block replacement pool.
 */
#ifndef CONFIG_FLASH_BBM_REMAP_POOL_GOOD_BLOCKS
#define CONFIG_FLASH_BBM_REMAP_POOL_GOOD_BLOCKS 16u
#endif

/**
 * @brief Number of tail erase blocks searched for BBT copies and remap pool.
 *
 * This window is fixed so bad blocks in the flash tail do not keep reducing
 * user-visible logical capacity.
 */
#ifndef CONFIG_FLASH_BBM_SPARE_SEARCH_BLOCKS
#define CONFIG_FLASH_BBM_SPARE_SEARCH_BLOCKS 64u
#endif

/**
 * @brief Number of tail good blocks that must remain for BBT placement.
 */
#ifndef CONFIG_FLASH_BBM_BBT_WINDOW_SIZE
#define CONFIG_FLASH_BBM_BBT_WINDOW_SIZE 4u
#endif

/**
 * @brief Maximum number of replacement-pool blocks.
 */
#ifndef CONFIG_FLASH_BBM_MAX_POOL_SIZE
#define CONFIG_FLASH_BBM_MAX_POOL_SIZE CONFIG_FLASH_BBM_MAX_BLOCKS
#endif

/**
 * @brief Maximum number of remap entries in a BBT.
 */
#ifndef CONFIG_FLASH_BBM_MAX_REMAP_ITEMS
#define CONFIG_FLASH_BBM_MAX_REMAP_ITEMS CONFIG_FLASH_BBM_MAX_BLOCKS
#endif

/**
 * @brief Maximum NAND erase blocks tracked by the in-RAM BBT arrays.
 *
 * 4096 blocks covers 512 MiB at 128 KiB/block.
 */
#ifndef CONFIG_FLASH_BBM_MAX_BLOCKS
#define CONFIG_FLASH_BBM_MAX_BLOCKS 4096u
#endif

/*
 * ============================================================================
 * Include common types AFTER the user-facing knobs so the defaults above take
 * priority over flash_common.h's fallback definitions.
 * ============================================================================
 */
#include "flash_common.h"

/*
 * ============================================================================
 * Flash-type-dependent mock defaults — these use FLASH_TYPE_NAND from
 * flash_common.h, so they must come after the include.
 * ============================================================================
 */

/**
 * @brief Mock backend flash type.
 */
#ifndef CONFIG_FLASH_MOCK_TYPE
#define CONFIG_FLASH_MOCK_TYPE FLASH_TYPE_NAND
#endif

/**
 * @brief Mock backend total size in bytes.
 */
#ifndef CONFIG_FLASH_MOCK_TOTAL_SIZE
#define CONFIG_FLASH_MOCK_TOTAL_SIZE (1u * 1024u * 1024u)
#endif

/**
 * @brief Mock backend page size in bytes.
 */
#ifndef CONFIG_FLASH_MOCK_PAGE_SIZE
#if (CONFIG_FLASH_MOCK_TYPE == FLASH_TYPE_NAND)
#define CONFIG_FLASH_MOCK_PAGE_SIZE 2048u
#else
#define CONFIG_FLASH_MOCK_PAGE_SIZE 256u
#endif
#endif

/**
 * @brief Mock backend erase-block size in bytes.
 */
#ifndef CONFIG_FLASH_MOCK_BLOCK_SIZE
#if (CONFIG_FLASH_MOCK_TYPE == FLASH_TYPE_NAND)
#define CONFIG_FLASH_MOCK_BLOCK_SIZE (128u * 1024u)
#else
#define CONFIG_FLASH_MOCK_BLOCK_SIZE 2048u
#endif
#endif

/**
 * @brief Mock backend logical erase size in bytes.
 *
 * This size is used by upper layers as the minimal logical erase unit.
 */
#ifndef CONFIG_FLASH_MOCK_LOGICAL_ERASE_SIZE
#if (CONFIG_FLASH_MOCK_TYPE == FLASH_TYPE_NAND)
#define CONFIG_FLASH_MOCK_LOGICAL_ERASE_SIZE (128u * 1024u)
#else
#define CONFIG_FLASH_MOCK_LOGICAL_ERASE_SIZE 2048u
#endif
#endif

/**
 * @brief Mock backend UUID length in bytes.
 */
#ifndef CONFIG_FLASH_MOCK_UUID_SIZE
#define CONFIG_FLASH_MOCK_UUID_SIZE 16u
#endif

/**
 * @brief Mock backend bad-block count.
 *
 * The mock backend will mark the last N blocks as bad for validation.
 */
#ifndef CONFIG_FLASH_MOCK_BAD_BLOCK_COUNT
#define CONFIG_FLASH_MOCK_BAD_BLOCK_COUNT 2u
#endif


#ifndef FLASH_BOOT_LOG_ENABLE
#define FLASH_BOOT_LOG_ENABLE 1
#endif



#if CONFIG_FLASH_ENABLE_BBM

#ifndef CONFIG_FLASH_BBM_REMAP_POOL_MIN
#ifdef CONFIG_FLASH_BBM_REMAP_POOL_GOOD_BLOCKS
#define CONFIG_FLASH_BBM_REMAP_POOL_MIN CONFIG_FLASH_BBM_REMAP_POOL_GOOD_BLOCKS
#else
#define CONFIG_FLASH_BBM_REMAP_POOL_MIN 16u
#endif
#endif
#endif

/**
 * @brief Enable FLASH_PROGRAM_FIXTURE
 */

#ifndef CONFIG_FLASH_PROGRAM_FIXTURE
#define CONFIG_FLASH_PROGRAM_FIXTURE 0
#endif
#endif


#endif

