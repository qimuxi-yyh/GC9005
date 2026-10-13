/**
 * @file flash_drv.h
 * @brief Low-level flash adapter used by upper flash layers.
 */

#ifndef FLASH_DRV_H
#define FLASH_DRV_H

#include <stdint.h>
#include "flash_common.h"
#include "flash_cfg.h"

/**
 * @brief Initialize the selected physical flash.
 *
 * @param id Physical flash chip to select before probing.
 * @param out Output snapshot populated with DRV-layer physical parameters.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_init(flash_id_t id, flash_base_param_t *out);

/**
 * @brief Clear cached DRV state so the next init performs a fresh probe.
 *
 * @return None.
 */
void flash_drv_deinit(void);

/**
 * @brief Get current flash geometry.
 *
 * @return Pointer to internal physical geometry after successful init, otherwise NULL.
 */
const flash_info_t *flash_drv_get_info(void);

/**
 * @brief Read raw bytes from physical flash space.
 *
 * @param addr Raw physical byte address.
 * @param data Destination buffer. Must be non-NULL when len is nonzero.
 * @param len Number of bytes to read.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_read(uint32_t addr, uint8_t *data, uint32_t len);

/**
 * @brief Write raw bytes into physical flash space.
 *
 * @param addr Raw physical byte address.
 * @param data Source buffer. Must be non-NULL when len is nonzero.
 * @param len Number of bytes to write.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_write(uint32_t addr, const uint8_t *data, uint32_t len);

/**
 * @brief Erase one minimal raw erase unit which contains `addr`.
 *
 * @param addr Raw physical address inside the erase unit.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_erase_unit(uint32_t addr);

/**
 * @brief Erase a raw address range.
 *
 * @param addr Raw physical start address.
 * @param len Number of bytes requested for erase.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_erase(uint32_t addr, uint32_t len);

/**
 * @brief Read flash UUID into caller-provided buffer.
 *
 * @param uuid Destination buffer. Must be non-NULL when len is nonzero.
 * @param len Maximum number of UUID bytes to copy.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_read_uuid(uint8_t *uuid, uint32_t len);

/**
 * @brief Enable flash write protection.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_wp_set(void);

/**
 * @brief Disable flash write protection.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_wp_reset(void);

/**
 * @brief Query raw NAND bad-block state.
 *
 * @param block_index Physical erase-block index.
 * @return 1 if bad, 0 if good, or a negative flash_status_t value.
 */
int32_t flash_drv_is_bad_block(uint32_t block_index);

/**
 * @brief Debug-only read of raw NAND factory marker bytes from spare area.
 *
 * @param block_index Physical erase-block index.
 * @param page_offset Page offset inside the block.
 * @param marker_offset Offset inside spare/OOB area.
 * @param marker Destination buffer.
 * @param len Number of bytes to read.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_debug_read_bbm_marker(uint32_t block_index,
                                        uint32_t page_offset,
                                        uint32_t marker_offset,
                                        uint8_t *marker,
                                        uint32_t len);
int32_t flash_drv_debug_read_nand_cache(uint32_t row_addr,
                                        uint32_t column,
                                        uint8_t *data,
                                        uint32_t len,
                                        uint8_t *status_out);

/**
 * @brief Mark a raw NAND block as bad.
 *
 * @param block_index Physical erase-block index.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_mark_bad_block(uint32_t block_index);

/**
 * @brief Write one byte to NAND OOB (spare) area.
 *
 * @param block_index Physical erase-block index.
 * @param page_offset Page offset inside the block.
 * @param offset Byte offset within OOB area.
 * @param data Value to write.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_write_oob(uint32_t block_index, uint32_t page_offset,
                            uint32_t offset, uint8_t data);

/**
 * @brief Read from NAND OOB (spare) area.
 *
 * @param block_index Physical erase-block index.
 * @param page_offset Page offset inside the block.
 * @param offset Byte offset within OOB area.
 * @param data Destination buffer.
 * @param len Number of bytes to read.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_read_oob(uint32_t block_index, uint32_t page_offset,
                           uint32_t offset, uint8_t *data, uint32_t len);

/**
 * @brief Check whether a raw NAND page is still erased.
 *
 * @param page_index Physical NAND page index.
 * @return 1 if page is all 0xFF, 0 if programmed, or a negative flash_status_t value.
 */
int32_t flash_drv_is_page_free(uint32_t page_index);

/**
 * @brief Program one raw NAND page.
 *
 * @param page_index Physical NAND page index.
 * @param data Source buffer with exactly one page of data.
 * @param len Number of bytes to program; must equal physical page size.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_prog_page(uint32_t page_index, const uint8_t *data, uint32_t len);

/**
 * @brief Read a raw NAND page fragment.
 *
 * @param page_index Physical NAND page index.
 * @param offset Byte offset inside the page.
 * @param data Destination buffer. Must be non-NULL when len is nonzero.
 * @param len Number of bytes to read from the page.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_read_page(uint32_t page_index, uint32_t offset, uint8_t *data, uint32_t len);

/**
 * @brief Copy one raw NAND page to another page.
 *
 * @param src_page_index Source physical NAND page index.
 * @param dst_page_index Destination physical NAND page index.
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_copy_page(uint32_t src_page_index, uint32_t dst_page_index);

#endif
