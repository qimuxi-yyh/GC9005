/**
 * @file flash_nand_bbm.h
 * @brief Internal NAND bad-block management layer using a traditional BBT.
 */

#ifndef FLASH_NAND_BBM_H
#define FLASH_NAND_BBM_H

#include <stdint.h>
#include "flash_common.h"
#include "flash_cfg.h"


typedef struct
{
    uint32_t total_blocks;     /**< Total physical NAND blocks; must be <= 65535. */
    uint32_t pages_per_block;  /**< Number of pages in one NAND block. */
    uint32_t page_data_size;   /**< NAND page data size in bytes. */
    uint8_t remap_pool_min;    /**< Minimum number of good blocks reserved for remap pool. */
} flash_nand_bbm_config_t;

typedef struct
{
    uint32_t bbt_primary_block; /**< Physical block index holding one active BBT copy. */
    uint32_t bbt_mirror_block;  /**< Physical block index holding another active BBT copy. */
    uint32_t bbt_sequence;      /**< Monotonic sequence number of the active BBT contents. */
    uint32_t bbt_block[2];      /**< Active BBT copy slots; equivalent to primary/mirror. */
    uint32_t pool_start;        /**< First logical block after the user-visible area. */
    uint32_t pool_size;         /**< Number of good blocks reserved for bad-block replacement. */
    uint32_t pool_free_count;   /**< Replacement pool blocks not currently consumed. */
    uint32_t pool_consumed;     /**< Replacement pool blocks allocated or retired. */
    uint32_t remap_items;       /**< Number of non-identity LBA->PBA mappings. */
    uint32_t factory_bad_count; /**< Number of factory-marked bad blocks. */
    uint32_t worn_bad_count;    /**< Number of blocks retired at runtime. */
} flash_nand_bbm_debug_t;

typedef enum
{
    FLASH_NAND_BBM_BLOCK_GOOD = 0,        /**< Physical block is usable. */
    FLASH_NAND_BBM_BLOCK_FACTORY_BAD = 1, /**< Physical block is factory-marked bad. */
    FLASH_NAND_BBM_BLOCK_WORN_BAD = 2,    /**< Physical block was retired at runtime. */
    FLASH_NAND_BBM_BLOCK_RESERVED = 3     /**< Physical block is reserved by BBM. */
} flash_nand_bbm_block_state_t;

/**
 * @brief Initialize BBT and restore logical-to-physical mapping.
 *
 * @param cfg Physical NAND geometry/configuration. DRV must already be initialized.
 * @return FLASH_STATUS_OK on success, FLASH_STATUS_ENOTSUP for non-NAND,
 *         or another negative flash_status_t value.
 */
int32_t flash_nand_bbm_init(const flash_nand_bbm_config_t *cfg);

/**
 * @brief Clear BBM cached mapping and debug state.
 *
 * @return None.
 */
void flash_nand_bbm_deinit(void);

/**
 * @brief Read whole logical NAND blocks.
 *
 * @param lba First logical block address.
 * @param buf Destination buffer. Must hold count whole blocks.
 * @param count Number of logical blocks to read.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_nand_bbm_read(uint32_t lba, uint8_t *buf, uint32_t count);

/**
 * @brief Write whole logical NAND blocks.
 *
 * @param lba First logical block address.
 * @param buf Source buffer. Must contain count whole blocks.
 * @param count Number of logical blocks to write.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_nand_bbm_write(uint32_t lba, const uint8_t *buf, uint32_t count);

/**
 * @brief Erase whole logical NAND blocks.
 *
 * @param lba First logical block address.
 * @param count Number of logical blocks to erase.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_nand_bbm_erase(uint32_t lba, uint32_t count);

/**
 * @brief Get BBM logical capacity in blocks.
 *
 * @return Logical block count after BBM reservations, or 0 before init.
 */
uint32_t flash_nand_bbm_get_capacity(void);

/**
 * @brief Get BBM debug-only BBT placement information.
 *
 * @param debug Destination debug snapshot. Ignored when NULL.
 */
void flash_nand_bbm_get_debug(flash_nand_bbm_debug_t *debug);

/**
 * @brief Rebuild the BBT from scratch using current flash geometry.
 *
 * Rescans all blocks for factory bad markers, rebuilds the remap pool and
 * BBT window, and persists two fresh BBT copies.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_nand_bbm_reinit(void);

/**
 * @brief Erase a raw physical block through the DRV layer.
 *
 * Bypasses BBM mappings; use only for diagnostic/maintenance operations
 * such as clearing a bad-block marker via full block erase.
 *
 * @param pba Physical block address.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_nand_bbm_physical_erase_block(uint32_t pba);

/**
 * @brief Query BBM's current state for one physical NAND block.
 *
 * @param block Physical block index.
 * @param state_out Output state. Must be non-NULL.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_nand_bbm_get_block_state(uint32_t block, flash_nand_bbm_block_state_t *state_out);

/**
 * @brief Read the first page of one physical block through BBM debug path.
 *
 * This is intended for shell/diagnostic commands that need to inspect BBM
 * metadata blocks without reaching into the low-level HAL directly.
 *
 * @param block Physical block index.
 * @param data Destination buffer of at least one physical page.
 * @param len Destination buffer size in bytes.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_nand_bbm_debug_read_block_first_page(uint32_t block, uint8_t *data, uint32_t len);

/**
 * @brief Get the physical block mapped to a logical block.
 *
 * @param lba Logical block address.
 * @param pba_out Destination for physical block address.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_nand_bbm_get_physical_block(uint32_t lba, uint32_t *pba_out);


#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
void flash_nand_bbm_test_reset_state(void);
int32_t flash_nand_bbm_test_get_physical_block(uint32_t logical_block, uint32_t *physical_block);
int32_t flash_nand_bbm_test_force_persist(void);
int32_t flash_nand_bbm_test_set_sequence(uint32_t sequence);
int32_t flash_nand_bbm_test_write_copy(uint32_t block, uint32_t sequence);
#endif /* CONFIG_FLASH_ENABLE_MOCK_BACKEND */

#endif /* FLASH_NAND_BBM_H */
