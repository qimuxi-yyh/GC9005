/**
 * @file flash_drv_mock.h
 * @brief Optional RAM-backed flash simulation used for FlashDriver verification.
 */

#ifndef FLASH_DRV_MOCK_H
#define FLASH_DRV_MOCK_H

#include <stdint.h>

#include "flash_cfg.h"

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
/**
 * @brief Initialize the RAM-backed mock flash backend.
 *
 * @param[out] info Output geometry and identity populated by the mock backend.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 *
 * @note This backend is compiled only when CONFIG_FLASH_ENABLE_MOCK_BACKEND=1.
 */
int32_t flash_drv_mock_init(flash_info_t *info);
/**
 * @brief Read bytes from mock physical address space.
 *
 * @param[in]  addr Byte offset within the mock storage array.
 * @param[out] data Destination buffer. Must be non-NULL when len is nonzero.
 * @param[in]  len Number of bytes to read.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_mock_read(uint32_t addr, uint8_t *data, uint32_t len);
/**
 * @brief Program bytes into mock physical address space (1-to-0 semantics).
 *
 * @param[in] addr Byte offset within the mock storage array.
 * @param[in] data Source buffer. Must be non-NULL when len is nonzero.
 * @param[in] len Number of bytes to program.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 *
 * @note The mock backend enforces NOR/NAND-like programming semantics:
 *       programming may only clear bits from 1 to 0. Attempting to set a bit
 *       from 0 back to 1 returns FLASH_STATUS_EIO.
 */
int32_t flash_drv_mock_write(uint32_t addr, const uint8_t *data, uint32_t len);
/**
 * @brief Erase one minimal mock physical erase unit containing @p addr.
 *
 * @param[in] addr Byte offset inside the erase unit to erase.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_mock_erase_unit(uint32_t addr);
/**
 * @brief Erase a mock physical address range.
 *
 * @param[in] addr Byte offset start.
 * @param[in] len Number of bytes requested for erase.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_mock_erase(uint32_t addr, uint32_t len);
/**
 * @brief Read mock UUID bytes.
 *
 * @param[out] uuid Destination buffer. Must be non-NULL when len is nonzero.
 * @param[in]  len Maximum number of UUID bytes to copy.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_mock_read_uuid(uint8_t *uuid, uint32_t len);
/**
 * @brief Enable mock write protection (reject program/erase operations).
 *
 * @return FLASH_STATUS_OK.
 */
int32_t flash_drv_mock_wp_set(void);
/**
 * @brief Disable mock write protection.
 *
 * @return FLASH_STATUS_OK.
 */
int32_t flash_drv_mock_wp_reset(void);
/**
 * @brief Query mock bad-block bitmap.
 *
 * @param[in] block_index Physical erase-block index.
 *
 * @return 1 if bad, 0 if good, or a negative flash_status_t value.
 */
int32_t flash_drv_mock_is_bad_block(uint32_t block_index);
/**
 * @brief Mark one mock physical erase block as bad.
 *
 * @param[in] block_index Physical erase-block index.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_mock_mark_bad_block(uint32_t block_index);
/**
 * @brief Check whether one mock NAND page is still erased (all 0xFF).
 *
 * @param[in] page_index Physical page index.
 *
 * @return 1 if free, 0 if programmed, or a negative flash_status_t value.
 */
int32_t flash_drv_mock_is_page_free(uint32_t page_index);
/**
 * @brief Program one full mock NAND page.
 *
 * @param[in] page_index Physical page index.
 * @param[in] data Source buffer for one page.
 * @param[in] len Number of bytes to program; must equal physical page size.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_mock_prog_page(uint32_t page_index, const uint8_t *data, uint32_t len);
/**
 * @brief Read a mock NAND page fragment.
 *
 * @param[in]  page_index Physical page index.
 * @param[in]  offset Byte offset within the page.
 * @param[out] data Destination buffer. Must be non-NULL when len is nonzero.
 * @param[in]  len Number of bytes to read.
 *
 * @return FLASH_STATUS_OK on success, or a negative flash_status_t value.
 */
int32_t flash_drv_mock_read_page(uint32_t page_index, uint32_t offset, uint8_t *data, uint32_t len);
/**
 * @brief Select a mock chip index (accepted for compatibility).
 *
 * @param[in] selection Requested chip index.
 *
 * @return FLASH_STATUS_OK.
 */
int32_t flash_drv_mock_select(uint32_t selection);
/**
 * @brief Reset mock storage, geometry overrides, bad-block bitmap, and WP state.
 *
 * @return FLASH_STATUS_OK.
 */
int32_t flash_drv_mock_test_reset(void);
/**
 * @brief Override selected mock geometry fields for negative tests.
 *
 * @param[in] type Flash type to report.
 * @param[in] page_size Page size to report, or 0 to keep default.
 * @param[in] block_count Block count to report, or 0 to keep default.
 *
 * @return FLASH_STATUS_OK.
 */
int32_t flash_drv_mock_test_override_geometry(flash_type_t type, uint32_t page_size, uint32_t block_size, uint32_t block_count);
/**
 * @brief Clear all mock bad-block bits.
 *
 * @return FLASH_STATUS_OK.
 */
int32_t flash_drv_mock_test_clear_bad_blocks(void);
/**
 * @brief Force raw bytes into mock storage, bypassing bad-block/WP/program rules.
 *
 * @param[in] addr Byte offset.
 * @param[in] data Source bytes.
 * @param[in] len Byte count.
 *
 * @return FLASH_STATUS_OK on success, otherwise FLASH_STATUS_EINVAL.
 */
int32_t flash_drv_mock_test_poke(uint32_t addr, const uint8_t *data, uint32_t len);
#endif

#endif
