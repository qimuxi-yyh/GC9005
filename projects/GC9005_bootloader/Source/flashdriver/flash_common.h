/**
 * @file flash_common.h
 * @brief Common data types shared by the flash software library layers.
 */

#ifndef FLASH_COMMON_H
#define FLASH_COMMON_H

#include <stdint.h>

/* Iron rule: erase_unit means NOR sector and NAND block. If a later design
 * conflicts with this rule, keep this rule and fix the caller. */

/**
 * @brief Maximum length of flash name string (including '\0').
 */
#define FLASH_NAME_MAX_LEN 32u

/**
 * @brief Maximum UUID length supported by the library.
 */
#define FLASH_UUID_MAX_LEN 16u


typedef enum
{
    FLASH_TYPE_NOR = 0,  /**< NOR flash: byte readable, page/sector programmable, no BBM layer. */
    FLASH_TYPE_NAND = 1  /**< NAND flash: page programmable and requires BBM for logical access. */
} flash_type_t;

typedef enum
{
    FLASH_ID_0 = 0, /**< First physical flash chip or default HAL selection. */
    FLASH_ID_1 = 1  /**< Second physical flash chip when chip-select support is enabled. */
} flash_id_t;

typedef enum
{
    FLASH_STATUS_OK = 0,          /**< Operation completed successfully. */
    FLASH_STATUS_EINVAL = -1,     /**< Invalid argument, range, or layer state. */
    FLASH_STATUS_EIO = -2,        /**< Low-level flash or HAL I/O error. */
    FLASH_STATUS_ENOTSUP = -3,    /**< Operation is not supported by current flash type/path. */
    FLASH_STATUS_EALIGN = -4,     /**< Address, length, page, or block alignment is invalid. */
    FLASH_STATUS_ENOMEM = -5,     /**< Required RAM buffer or table capacity is insufficient. */
    FLASH_STATUS_EBADBLOCK = -6,  /**< NAND bad block was found or operation hit a bad block. */
    FLASH_STATUS_EECC = -7,       /**< ECC error was reported by a lower layer. */
    FLASH_STATUS_EFULL = -8,      /**< Replacement pool or reserved space is exhausted. */
    FLASH_STATUS_ENOTFOUND = -9,  /**< Persistent metadata was not found. */
    FLASH_STATUS_EPERM = -10      /**< Operation is blocked by init state or write protection. */
} flash_status_t;

/**
 * @brief Physical flash geometry and capabilities discovered by the backend.
 *
 * DRV fills this structure from `gc9005_flash.c` or the optional mock backend.
 * BBM uses the extra NAND fields, while upper layers mainly consume
 * `flash_base_param_t`.
 */
typedef struct
{
    flash_type_t type;                 /**< Physical media type detected by the driver. */
    uint32_t total_size;               /**< Raw physical capacity in bytes. */
    uint32_t page_size;                /**< Program/read page size in bytes. */
    uint32_t block_size;               /**< Physical erase block size in bytes. */
    uint32_t physical_erase_size;      /**< Erase unit: NOR sector, NAND block. Do not reinterpret. */
    uint32_t logical_erase_size;       /**< Erase unit before IF/RMW finalization: NOR sector, NAND block. */
    uint32_t uuid_size;                /**< Number of valid bytes in uuid[]. */
    uint32_t block_count;              /**< Total physical erase blocks. */
    uint32_t pages_per_block;          /**< Number of pages in one physical block. */
    uint32_t jedec_id;                 /**< JEDEC ID reported by the HAL probe. */
    uint32_t sector_size;              /**< NOR sector size or NAND block size. */
    uint32_t oob_size;                 /**< NAND out-of-band bytes per page; zero for NOR. */
    uint32_t ecc_step_size;            /**< NAND ECC step size in bytes; zero when unknown/NOR. */
    uint32_t ecc_strength;             /**< NAND correctable bit count per ECC step. */
    uint32_t feature_flags;            /**< Driver-specific capability bitmask. */
    char name[FLASH_NAME_MAX_LEN];     /**< NUL-terminated flash model/name. */
    uint8_t uuid[FLASH_UUID_MAX_LEN];  /**< UUID bytes cached at probe time when available. */
} flash_info_t;

/**
 * @brief Physical flash parameters exported by the DRV layer.
 */
typedef struct
{
    flash_id_t id;                 /**< Selected flash chip. */
    flash_type_t type;             /**< Physical flash media type. */
    uint32_t total_size;           /**< Physical flash capacity in bytes. */
    uint32_t page_size;            /**< Physical page or program unit size. */
    uint32_t block_size;           /**< Physical erase block size. */
    uint32_t erase_size;           /**< Erase unit: NOR sector, NAND block. Do not reinterpret. */
    uint32_t block_count;          /**< Number of physical erase blocks. */
    uint32_t pages_per_block;      /**< Number of pages in one physical block. */
    uint32_t jedec_id;             /**< JEDEC identifier reported by the chip. */
    uint32_t uuid_size;            /**< Valid UUID length in bytes. */
    uint8_t uuid[FLASH_UUID_MAX_LEN]; /**< Flash unique identifier bytes. */
    char name[FLASH_NAME_MAX_LEN]; /**< Human-readable flash name. */
} flash_base_param_t;

/**
 * @brief NAND BBM parameters added on top of the physical flash.
 */
typedef struct
{
    uint32_t logical_capacity;     /**< Capacity exposed after BBM reservations. */
    uint32_t logical_block_count;  /**< Logical block count exposed to upper layers. */
    uint32_t remap_pool_start;     /**< First physical block in the remap pool. */
    uint32_t remap_pool_count;     /**< Number of physical blocks in the remap pool. */
    uint32_t free_remap_count;     /**< Remaining unused remap blocks. */
    uint32_t factory_bad_count;    /**< Bad blocks found at factory-scan time. */
    uint32_t worn_bad_count;       /**< Blocks marked bad while running. */
} flash_bbm_param_t;

#if CONFIG_FLASH_ENABLE_RMW
/**
 * @brief RMW parameters added when the RMW layer is compiled in.
 */
typedef struct
{
    uint32_t unit_size;            /**< One read-modify-write unit in bytes. */
    uint32_t buffer_size;          /**< Internal RMW buffer size in bytes. */
    uint8_t cross_unit_write_supported; /**< Nonzero if writes may cross unit boundaries. */
} flash_rmw_param_t;
#endif

/**
 * @brief Final logical flash view exported by the IF layer.
 */
typedef struct
{
    uint32_t logical_capacity;     /**< Final capacity visible to application code. */
    uint32_t logical_erase_size;   /**< Final minimal erase unit visible to application code. */
} flash_if_param_t;

/**
 * @brief Complete flash context, split by layer without duplicated fields.
 */
typedef struct
{
    flash_base_param_t base;       /**< DRV physical flash parameters. */
#if CONFIG_FLASH_ENABLE_BBM
    flash_bbm_param_t bbm;         /**< BBM-only NAND parameters. Valid for NAND. */
#endif
#if CONFIG_FLASH_ENABLE_RMW
    flash_rmw_param_t rmw;         /**< RMW-only parameters. */
#endif
    flash_if_param_t ifx;          /**< IF final logical view. */
} flash_context_t;

#endif
