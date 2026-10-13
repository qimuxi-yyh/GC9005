//#include <rtthread.h>
//#include <finsh.h>
#include <string.h>
#include <stdlib.h>

#include "flash_cfg.h"
#include "flash_drv.h"
#if CONFIG_FLASH_ENABLE_SHELL
#ifdef CONFIG_FLASH_9005_CFG
#include "gc9005_flash.h"
#endif
#if CONFIG_FLASH_ENABLE_CHIP_SELECT && !CONFIG_FLASH_ENABLE_MOCK_BACKEND

#endif
#if CONFIG_FLASH_ENABLE_MOCK_BACKENsD
#include "flash_drv_mock.h"
#endif
#include "flash_if.h"
#if CONFIG_FLASH_ENABLE_BBM
#include "flash_nand_bbm.h"
#endif
extern uint8_t NandFlashBuffer[];
#if CONFIG_FLASH_ENABLE_CHIP_SELECT && !CONFIG_FLASH_ENABLE_MOCK_BACKEND
extern uint32_t qspi_read_jedec_id(void);
#endif
#if CONFIG_FLASH_ENABLE_BBM

/* Mirrors flash_bbm_disk_header_t (flash_nand_bbm.c) — must stay byte-identical. */
typedef struct
{
    uint32_t magic;          /**< BBT magic 0x4E424201. */
    uint8_t  version;        /**< BBT format version. */
    uint8_t  reserved;       /**< Reserved, always 0. */
    uint16_t remap_items;    /**< Number of remap entries. */
    uint32_t total_blocks;   /**< Physical block count. */
    uint32_t sequence;       /**< Monotonic BBT sequence number. */
    uint32_t pool_start;     /**< First pool block. */
    uint16_t pool_size;      /**< Target good blocks in pool. */
    uint16_t pool_consumed;  /**< Allocated pool blocks. */
} flash_shell_bbt_header_t;

/** Maximum number of factory bad blocks that can be backed up. */
#define NAND_BAD_BACKUP_MAX 256u

/** Backup buffer for factory bad block PBAs. */
static uint32_t g_nand_bad_backup[NAND_BAD_BACKUP_MAX];
/** Number of valid entries in the backup buffer. */
static uint32_t g_nand_bad_backup_count;

static void nand_bad_backup_clear(void)
{
    memset(g_nand_bad_backup, 0, sizeof(g_nand_bad_backup));
    g_nand_bad_backup_count = 0u;
}

static int nand_bad_backup_contains(uint32_t pba)
{
    uint32_t i;
    for (i = 0u; i < g_nand_bad_backup_count; ++i)
    {
        if (g_nand_bad_backup[i] == pba)
        {
            return 1;
        }
    }
    return 0;
}
#endif

/**
 * @brief Print UUID bytes as uppercase hexadecimal.
 *
 * @param uuid UUID byte buffer.
 * @param len Number of bytes to print.
 * @return None.
 */
static void print_uuid(const uint8_t *uuid, uint32_t len);
/**
 * @brief Print a simple hexadecimal dump.
 *
 * @param data Buffer to print.
 * @param addr Address shown at the left side of the dump.
 * @param len Number of bytes to print.
 * @return None.
 */
static void hexdump(const uint8_t *data, uint32_t addr, uint32_t len);
#if CONFIG_FLASH_ENABLE_BBM
/**
 * @brief Print one persisted NAND BBT copy and optionally dump raw bytes.
 *
 * @param name Label printed for the BBT copy.
 * @param block Physical block containing the BBT copy.
 * @param dump_len Number of bytes to hexdump from the first page.
 * @return None.
 */
static void print_bbt_copy(const char *name, uint32_t block, uint32_t dump_len);
#endif

/**
 * @brief Shell command: print current flash geometry and logical parameters.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_info(int argc, char **argv)
{
    const flash_context_t *params;
    const flash_base_param_t *base;
    uint8_t uuid_buf[16];
    int32_t status;

    (void)argc;
    (void)argv;

    params = flash_get_params();
    if (params == 0)
    {
        rt_kprintf("Flash not initialized. Run flash_init first.\n");
        return -1;
    }

    base = &params->base;

    rt_kprintf("=== Flash Info ===\n");
    rt_kprintf("Name:       %s\n", base->name);
    rt_kprintf("Type:       %s (%d)\n",
               base->type == FLASH_TYPE_NOR ? "NOR" : "NAND", (int)base->type);
    rt_kprintf("JEDEC ID:   0x%08lX\n", (unsigned long)base->jedec_id);
    rt_kprintf("Total Size: %lu bytes (%lu KB)\n",
               (unsigned long)base->total_size,
               (unsigned long)(base->total_size / 1024u));
    rt_kprintf("Page Size:  %lu bytes\n", (unsigned long)base->page_size);
    rt_kprintf("Block Size: %lu bytes (%lu KB)\n",
               (unsigned long)base->block_size,
               (unsigned long)(base->block_size / 1024u));
    rt_kprintf("Block Count: %lu\n", (unsigned long)base->block_count);
    rt_kprintf("Pages/Block: %lu\n", (unsigned long)base->pages_per_block);
    rt_kprintf("Erase Size:  %lu bytes\n", (unsigned long)base->erase_size);

    status = flash_read_uuid(uuid_buf, sizeof(uuid_buf));
    if (status == FLASH_STATUS_OK)
    {
        rt_kprintf("UUID:       ");
        print_uuid(uuid_buf, base->uuid_size > 0u ? base->uuid_size : 8u);
    }

    rt_kprintf("RMW:        %s\n", CONFIG_FLASH_ENABLE_RMW ? "enabled" : "disabled");
    rt_kprintf("NAND Path:  %s\n", base->type == FLASH_TYPE_NAND ? "enabled" : "disabled");
    rt_kprintf("Logical Cap: %lu bytes (%lu KB)\n",
               (unsigned long)params->ifx.logical_capacity,
               (unsigned long)(params->ifx.logical_capacity / 1024u));
    rt_kprintf("Logical Ers: %lu bytes\n", (unsigned long)params->ifx.logical_erase_size);
#if CONFIG_FLASH_ENABLE_BBM
    if (base->type == FLASH_TYPE_NAND)
    {
        rt_kprintf("Remap Pool: start=%lu count=%lu free=%lu\n",
                   (unsigned long)params->bbm.remap_pool_start,
                   (unsigned long)params->bbm.remap_pool_count,
                   (unsigned long)params->bbm.free_remap_count);
        rt_kprintf("Bad Blocks: factory=%lu worn=%lu\n",
                   (unsigned long)params->bbm.factory_bad_count,
                   (unsigned long)params->bbm.worn_bad_count);
    }
#endif

    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_info, __cmd_flash_info, display flash geometry and info);

#if CONFIG_FLASH_ENABLE_BBM
/**
 * @brief Shell command: dump NAND BBT primary and mirror metadata.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector; argv[1] optionally sets dump length.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_bbt_dump(int argc, char **argv)
{
    const flash_context_t *params;
    flash_nand_bbm_debug_t debug;
    uint32_t dump_len;

    dump_len = 128u;
    if (argc >= 2)
    {
        dump_len = (uint32_t)strtoul(argv[1], NULL, 0);
        if (dump_len > 512u)
        {
            dump_len = 512u;
        }
    }

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND BBM is not initialized. Run flash_init first.\n");
        return -1;
    }

    memset(&debug, 0, sizeof(debug));
    flash_nand_bbm_get_debug(&debug);
    if ((debug.bbt_primary_block == 0u) && (debug.bbt_mirror_block == 0u) && (debug.bbt_sequence == 0u))
    {
        rt_kprintf("NAND BBM debug info is not ready.\n");
        return -1;
    }

    rt_kprintf("=== NAND BBT Dump ===\n");
    rt_kprintf("seq=%lu dump_len=%lu\n",
               (unsigned long)debug.bbt_sequence,
               (unsigned long)dump_len);
    print_bbt_copy("primary", debug.bbt_primary_block, dump_len);
    print_bbt_copy("mirror", debug.bbt_mirror_block, dump_len);
    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_bbt_dump, __cmd_flash_bbt_dump, dump NAND BBT copies);
#endif

/**
 * @brief Shell command: read flash data and print a hexdump.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector: flash_read <addr> <len>.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_read(int argc, char **argv)
{
    uint32_t addr;
    uint32_t len;
    int32_t status;
    uint8_t *buf;

    if (argc < 3)
    {
        rt_kprintf("Usage: flash_read <addr> <len>\n");
        return -1;
    }

    addr = (uint32_t)strtoul(argv[1], NULL, 0);
    len = (uint32_t)strtoul(argv[2], NULL, 0);

    if (len == 0u || len > 4096u)
    {
        rt_kprintf("Invalid length (1-4096)\n");
        return -1;
    }

    buf = (uint8_t *)rt_malloc(len);
    if (buf == NULL)
    {
        rt_kprintf("Memory allocation failed\n");
        return -1;
    }

    status = flash_read(addr, buf, len);
    if (status != FLASH_STATUS_OK)
    {
        rt_kprintf("Read failed: %d\n", (int)status);
        rt_free(buf);
        return -1;
    }

    hexdump(buf, addr, len);
    rt_free(buf);
    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_read, __cmd_flash_read, read and dump flash data);

/**
 * @brief Shell command: write a repeated byte pattern into flash.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector: flash_write <addr> <len> <byte>.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_write(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t addr;
    uint32_t len;
    uint32_t value;
    int32_t status;
    uint8_t *buf;

    if (argc < 4)
    {
        rt_kprintf("Usage: flash_write <addr> <len> <byte>\n");
        return -1;
    }

    params = flash_get_params();
    if (params == 0)
    {
        rt_kprintf("Flash not initialized. Run flash_init first.\n");
        return -1;
    }
    rt_kprintf("[flash%lu %s] addr=0x%08lX len=%s\n",
               params->base.type == FLASH_TYPE_NAND ? 1UL : 0UL,
               params->base.type == FLASH_TYPE_NAND ? "NAND" : "NOR",
               (unsigned long)strtoul(argv[1], NULL, 0),
               argv[2]);

    addr = (uint32_t)strtoul(argv[1], NULL, 0);
    len = (uint32_t)strtoul(argv[2], NULL, 0);
    value = (uint32_t)strtoul(argv[3], NULL, 0);

    if (len > 4096u)
    {
        rt_kprintf("Invalid length (0-4096)\n");
        return -1;
    }
    if (len == 0u)
    {
        status = flash_write(addr, (const uint8_t *)"", 0u);
        rt_kprintf("flash_write addr=0x%08lX len=0 status=%d\n",
                   (unsigned long)addr, (int)status);
        return (status == FLASH_STATUS_OK) ? 0 : -1;
    }

    buf = (uint8_t *)rt_malloc(len);
    if (buf == NULL)
    {
        rt_kprintf("Memory allocation failed\n");
        return -1;
    }

    memset(buf, (int)(value & 0xFFu), len);
    status = flash_write(addr, buf, len);
    rt_free(buf);

    rt_kprintf("flash_write addr=0x%08lX len=%lu byte=0x%02lX status=%d\n",
               (unsigned long)addr,
               (unsigned long)len,
               (unsigned long)(value & 0xFFu),
               (int)status);
    return (status == FLASH_STATUS_OK) ? 0 : -1;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_write, __cmd_flash_write, write repeated byte pattern to flash);

/**
 * @brief Shell command: erase a logical flash range.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector: flash_erase <addr> <size>.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_erase(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t addr;
    uint32_t size;
    int32_t status;

    if (argc < 3)
    {
        rt_kprintf("Usage: flash_erase <addr> <size>\n");
        return -1;
    }

    params = flash_get_params();
    if (params == 0)
    {
        rt_kprintf("Flash not initialized. Run flash_init first.\n");
        return -1;
    }
    rt_kprintf("[flash%lu %s] erase addr=0x%08lX size=%s\n",
               params->base.type == FLASH_TYPE_NAND ? 1UL : 0UL,
               params->base.type == FLASH_TYPE_NAND ? "NAND" : "NOR",
               (unsigned long)strtoul(argv[1], NULL, 0),
               argv[2]);

    addr = (uint32_t)strtoul(argv[1], NULL, 0);
    size = (uint32_t)strtoul(argv[2], NULL, 0);

    if (size == 0u)
    {
        rt_kprintf("Invalid size\n");
        return -1;
    }

    rt_kprintf("Erasing %lu bytes at 0x%08lX...\n",
               (unsigned long)size, (unsigned long)addr);
    status = flash_erase(addr, size);
    if (status != FLASH_STATUS_OK)
    {
        rt_kprintf("Erase failed: %d\n", (int)status);
        return -1;
    }

    rt_kprintf("Erase done.\n");
    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_erase, __cmd_flash_erase, erase flash range);

/**
 * @brief Shell command: erase the whole initialized logical flash chip.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector, unused.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_chip_erase(int argc, char **argv)
{
    const flash_context_t *params;
    int32_t status;

    params = flash_get_params();
    if (params == 0)
    {
        rt_kprintf("Flash not initialized. Run flash_init first.\n");
        return -1;
    }

    if ((argc < 2) || (rt_strcmp(argv[1], "confirm") != 0))
    {
        rt_kprintf("*** WARNING: chip-erase ALL data on flash%lu (%s) ***\n",
                   params->base.type == FLASH_TYPE_NAND ? 1UL : 0UL,
                   params->base.name);
        rt_kprintf("Usage: flash_chip_erase confirm\n");
        return -1;
    }

    rt_kprintf("Erasing entire flash%lu (%s): %lu bytes...\n",
               params->base.type == FLASH_TYPE_NAND ? 1UL : 0UL,
               params->base.name,
               (unsigned long)params->ifx.logical_capacity);
    status = flash_chip_erase();
    if (status != FLASH_STATUS_OK)
    {
        rt_kprintf("Chip erase failed: %d\n", (int)status);
        return -1;
    }

    rt_kprintf("Chip erase done.\n");
    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_chip_erase, __cmd_flash_chip_erase, erase whole initialized flash);

/**
 * @brief Shell command: initialize FlashDriver layers.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector; argv[1] optionally selects flash id 0/1.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_init(int argc, char **argv)
{
    int32_t status;
    flash_id_t id;

    id = FLASH_ID_0;
    if (argc >= 2)
    {
        uint32_t selection;

        selection = (uint32_t)strtoul(argv[1], NULL, 0);
        if (selection > 1u)
        {
            rt_kprintf("Invalid selection (0 or 1)\n");
            return -1;
        }
        id = (flash_id_t)selection;
    }

    status = flash_init(id);
    rt_kprintf("flash_init id=%lu status=%d\n", (unsigned long)id, (int)status);
    return (status == FLASH_STATUS_OK) ? 0 : -1;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_init, __cmd_flash_init, initialize flash driver layers);

/**
 * @brief Shell command: select and initialize flash chip 0 or 1.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector: flash_select <0|1>.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_select(int argc, char **argv)
{
    uint32_t selection;
    int32_t status;

    if (argc < 2)
    {
        rt_kprintf("Usage: flash_select <0|1>\n");
        rt_kprintf("  0 = internal code flash\n");
        rt_kprintf("  1 = external flash\n");
        return -1;
    }

    selection = (uint32_t)strtoul(argv[1], NULL, 0);
    if (selection > 1u)
    {
        rt_kprintf("Invalid selection (0 or 1)\n");
        return -1;
    }

    rt_kprintf("Initializing flash chip %lu...\n", (unsigned long)selection);
    status = flash_init((flash_id_t)selection);
    if (status != FLASH_STATUS_OK)
    {
        rt_kprintf("Flash init failed: %d\n", (int)status);
        return -1;
    }

    rt_kprintf("Flash init done. Use flash_info to verify.\n");
    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_select, __cmd_flash_select, initialize flash chip 0 or 1);

#if CONFIG_FLASH_ENABLE_CHIP_SELECT && !CONFIG_FLASH_ENABLE_MOCK_BACKEND
int cmd_flash_jedec(int argc, char **argv)
{
    uint32_t selection;
    uint32_t jedec;

    if (argc < 2)
    {
        rt_kprintf("Usage: flash_jedec <0|1>\n");
        return -1;
    }

    selection = (uint32_t)strtoul(argv[1], NULL, 0);
    if (selection > 1u)
    {
        rt_kprintf("Invalid selection (0 or 1)\n");
        return -1;
    }

    select_flash((FlashSelection)selection);
    jedec = qspi_read_jedec_id();
    rt_kprintf("flash_jedec chip=%lu id=0x%08lX\n",
               (unsigned long)selection,
               (unsigned long)jedec);
    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_jedec, __cmd_flash_jedec, read raw JEDEC ID from selected flash);
#endif

/**
 * @brief Shell command: enable flash write protection.
 *
 * @param argc Shell argument count, currently unused.
 * @param argv Shell argument vector, currently unused.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_wp_set(int argc, char **argv)
{
    int32_t status;

    (void)argc;
    (void)argv;

    status = flash_wp_set();
    if (status != FLASH_STATUS_OK)
    {
        rt_kprintf("Write protect set failed: %d\n", (int)status);
        return -1;
    }
    rt_kprintf("Write protect enabled.\n");
    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_wp_set, __cmd_flash_wp_set, enable flash write protect);

/**
 * @brief Shell command: disable flash write protection.
 *
 * @param argc Shell argument count, currently unused.
 * @param argv Shell argument vector, currently unused.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_wp_reset(int argc, char **argv)
{
    int32_t status;

    (void)argc;
    (void)argv;

    status = flash_wp_reset();
    if (status != FLASH_STATUS_OK)
    {
        rt_kprintf("Write protect clear failed: %d\n", (int)status);
        return -1;
    }
    rt_kprintf("Write protect disabled.\n");
    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_wp_reset, __cmd_flash_wp_reset, disable flash write protect);

/**
 * @brief Shell command: read NAND OOB (spare area) bytes and hexdump.
 *
 * Usage: nand_oob_read <pba> [page] [offset] [len]
 *   pba:    physical block index (0-based)
 *   page:   page within block (default 0)
 *   offset: byte offset within OOB (default 0)
 *   len:    bytes to read (default 8, max 64)
 *
 * Uses flash_drv_read_oob() to read the OOB area and prints a hex dump.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_oob_read(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t block;
    uint32_t page;
    uint32_t offset;
    uint32_t len;
    uint8_t buf[64];
    int32_t status;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }

    block = (argc >= 2) ? (uint32_t)strtoul(argv[1], NULL, 0) : 0u;
    page = (argc >= 3) ? (uint32_t)strtoul(argv[2], NULL, 0) : 0u;
    offset = (argc >= 4) ? (uint32_t)strtoul(argv[3], NULL, 0) : 0u;
    len = (argc >= 5) ? (uint32_t)strtoul(argv[4], NULL, 0) : 8u;

    if (block >= params->base.block_count)
    {
        rt_kprintf("Block %lu out of range (max %lu)\n",
                   (unsigned long)block,
                   (unsigned long)(params->base.block_count - 1u));
        return -1;
    }
    if (page >= params->base.pages_per_block)
    {
        rt_kprintf("Page %lu out of range (max %lu)\n",
                   (unsigned long)page,
                   (unsigned long)(params->base.pages_per_block - 1u));
        return -1;
    }
    if (len > sizeof(buf))
    {
        len = sizeof(buf);
    }

    status = flash_drv_read_oob(block, page, offset, buf, len);
    if (status == FLASH_STATUS_OK)
    {
        rt_kprintf("OOB pba=%lu page=%lu offset=%lu len=%lu\n",
                   (unsigned long)block, (unsigned long)page,
                   (unsigned long)offset, (unsigned long)len);
        hexdump(buf, 0u, len);
    }
    else
    {
        rt_kprintf("nand_oob_read pba=%lu page=%lu status=%d\n",
                   (unsigned long)block, (unsigned long)page, (int)status);
        return -1;
    }

    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_oob_read, __cmd_nand_oob_read, read NAND OOB bytes);

/**
 * @brief Shell command: write one byte to NAND OOB (spare area).
 *
 * Usage: nand_oob_write <block> <page> <offset> <byte>
 *   block:  physical block index (0-based)
 *   page:   page within block (0..63)
 *   offset: byte offset within OOB area (0..63)
 *   byte:   value to write (0x00..0xFF)
 *
 * Intended for diagnostic / fault-injection testing.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_oob_write(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t block;
    uint32_t page;
    uint32_t offset;
    uint32_t value;
    int32_t status;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }
    if (argc < 5)
    {
        rt_kprintf("Usage: nand_oob_write <block> <page> <offset> <byte>\n");
        return -1;
    }

    block  = (uint32_t)strtoul(argv[1], NULL, 0);
    page   = (uint32_t)strtoul(argv[2], NULL, 0);
    offset = (uint32_t)strtoul(argv[3], NULL, 0);
    value  = (uint32_t)strtoul(argv[4], NULL, 16);

    if (block >= params->base.block_count)
    {
        rt_kprintf("Block %lu out of range\n", (unsigned long)block);
        return -1;
    }
    if (page >= params->base.pages_per_block)
    {
        rt_kprintf("Page %lu out of range\n", (unsigned long)page);
        return -1;
    }

    status = flash_drv_write_oob(block, page, offset, (uint8_t)(value & 0xFFu));
    rt_kprintf("nand_oob_write pba=%lu page=%lu offset=%lu byte=0x%02lX status=%d\n",
               (unsigned long)block, (unsigned long)page,
               (unsigned long)offset, (unsigned long)(value & 0xFFu), (int)status);
    return (status == FLASH_STATUS_OK) ? 0 : -1;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_oob_write, __cmd_nand_oob_write, write NAND OOB byte);

/**
 * @brief Shell command: erase a NAND logical block through BBM.
 *
 * Usage: nand_erase_block <block>
 *
 * The logical block is translated and protected by the NAND BBM layer.
 * Use with care: this destroys all data in the logical block.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_erase_block(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t block;
    int32_t status;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_select 1 first.\n");
        return -1;
    }

    if (argc < 2)
    {
        rt_kprintf("Usage: nand_erase_block <block>\n");
        rt_kprintf("  block: logical block 0..%lu\n",
                   (unsigned long)(params->bbm.logical_block_count - 1u));
        return -1;
    }

    block = (uint32_t)strtoul(argv[1], NULL, 0);
    if (block >= params->bbm.logical_block_count)
    {
        rt_kprintf("Invalid logical block (max %lu)\n",
                   (unsigned long)(params->bbm.logical_block_count - 1u));
        return -1;
    }

    rt_kprintf("Erasing NAND logical block %lu through BBM...\n", (unsigned long)block);
#if CONFIG_FLASH_ENABLE_BBM
    status = flash_nand_bbm_erase(block, 1u);
#else
    status = FLASH_STATUS_ENOTSUP;
#endif
    if (status != FLASH_STATUS_OK)
    {
        rt_kprintf("Block erase failed lba=%lu status=%d\n",
                   (unsigned long)block, (int)status);
        return -1;
    }

    rt_kprintf("Logical block %lu erased OK.\n", (unsigned long)block);
    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_erase_block, __cmd_nand_erase_block, erase NAND logical block through BBM);

/**
 * @brief Shell command: mark NAND blocks as bad via OOB write.
 *
 * Usage: nand_mark_bad <pba> [pba2 ... pbaN]
 *
 * Writes 0x00 to the first OOB byte of page 0 of each target block,
 * matching the factory bad-block marker convention. Requires flash_drv
 * OOB write support (ZB35Q01 only).
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_mark_bad(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t block;
    int32_t status;
    int i;
    int failures;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }
    if (argc < 2)
    {
        rt_kprintf("Usage: nand_mark_bad <pba> [pba2 ... pbaN]\n");
        rt_kprintf("  Marks blocks as factory-bad via OOB byte0 = 0x00\n");
        rt_kprintf("  Requires ZB35Q01 NAND flash\n");
        return -1;
    }

    failures = 0;
    for (i = 1; i < argc; ++i)
    {
        block = (uint32_t)strtoul(argv[i], NULL, 0);
        if (block >= params->base.block_count)
        {
            rt_kprintf("pba=%lu OUT_OF_RANGE\n", (unsigned long)block);
            ++failures;
            continue;
        }
        status = flash_drv_mark_bad_block(block);
        rt_kprintf("pba=%lu mark_bad status=%d",
                   (unsigned long)block, (int)status);
        if (status == FLASH_STATUS_OK)
        {
            rt_kprintf(" OK\n");
        }
        else if (status == FLASH_STATUS_ENOTSUP)
        {
            rt_kprintf(" ENOTSUP (requires ZB35Q01 NAND)\n");
            ++failures;
        }
        else
        {
            rt_kprintf(" FAIL\n");
            ++failures;
        }
    }

    rt_kprintf("nand_mark_bad: %d/%d blocks marked\n",
               argc - 1 - failures, argc - 1);
    return (failures > 0) ? -1 : 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_mark_bad, __cmd_nand_mark_bad, mark NAND blocks as factory-bad);

/**
 * @brief Shell command: mark NAND blocks as good by erasing them.
 *
 * Usage: nand_mark_good <pba> [pba2 ... pbaN]
 *
 * Performs a full physical block erase on each target block, which
 * restores all bytes (including OOB) to 0xFF, clearing any factory
 * bad-block marker.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_mark_good(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t block;
    int32_t status;
    int i;
    int failures;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }
    if (argc < 2)
    {
        rt_kprintf("Usage: nand_mark_good <pba> [pba2 ... pbaN]\n");
        rt_kprintf("  Erases the block, restoring OOB to 0xFF\n");
        rt_kprintf("  WARNING: destroys all data in the physical block\n");
        return -1;
    }

    failures = 0;
    for (i = 1; i < argc; ++i)
    {
        block = (uint32_t)strtoul(argv[i], NULL, 0);
        if (block >= params->base.block_count)
        {
            rt_kprintf("pba=%lu OUT_OF_RANGE\n", (unsigned long)block);
            ++failures;
            continue;
        }
#if CONFIG_FLASH_ENABLE_BBM
        status = flash_nand_bbm_physical_erase_block(block);
#else
        {
            uint32_t addr = block * params->base.block_size;
            status = flash_drv_erase_unit(addr);
        }
#endif
        rt_kprintf("pba=%lu erase status=%d",
                   (unsigned long)block, (int)status);
        if (status == FLASH_STATUS_OK)
        {
            rt_kprintf(" OK\n");
        }
        else
        {
            rt_kprintf(" FAIL\n");
            ++failures;
        }
    }

    rt_kprintf("nand_mark_good: %d/%d blocks erased\n",
               argc - 1 - failures, argc - 1);
    return (failures > 0) ? -1 : 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_mark_good, __cmd_nand_mark_good, erase NAND blocks to clear bad markers);

/**
 * @brief Shell command: scan all NAND blocks and list bad-block indices.
 *
 * Usage: nand_scan_bad
 *
 * Reports the bad-block state already owned by the NAND BBM layer.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_scan_bad(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t block;
    uint32_t factory_bad_count;
    uint32_t worn_bad_count;

    (void)argc;
    (void)argv;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_select 1 first.\n");
        return -1;
    }

    rt_kprintf("Scanning %lu physical blocks through BBM state...\n",
               (unsigned long)params->base.block_count);

    factory_bad_count = 0u;
    worn_bad_count = 0u;
#if CONFIG_FLASH_ENABLE_BBM
    for (block = 0u; block < params->base.block_count; ++block)
    {
        flash_nand_bbm_block_state_t state;
        int32_t status;

        if ((block & 0xFFu) == 0u)
        {
            rt_kprintf("  scanning block %lu/%lu...\n",
                       (unsigned long)block, (unsigned long)params->base.block_count);
        }

        status = flash_nand_bbm_get_block_state(block, &state);
        if (status != FLASH_STATUS_OK)
        {
            rt_kprintf("  BBM state read error at block %lu status=%d\n",
                       (unsigned long)block, (int)status);
            return -1;
        }

        if (state == FLASH_NAND_BBM_BLOCK_FACTORY_BAD)
        {
            rt_kprintf("  FACTORY_BAD: block %lu\n", (unsigned long)block);
            ++factory_bad_count;
        }
        else if (state == FLASH_NAND_BBM_BLOCK_WORN_BAD)
        {
            rt_kprintf("  WORN_BAD: block %lu\n", (unsigned long)block);
            ++worn_bad_count;
        }
    }
#else
    rt_kprintf("BBM is disabled in this build.\n");
    return -1;
#endif

    if ((factory_bad_count == 0u) && (worn_bad_count == 0u))
    {
        rt_kprintf("No bad blocks found.\n");
    }
    else
    {
        rt_kprintf("Total bad blocks: factory=%lu worn=%lu total=%lu\n",
                   (unsigned long)factory_bad_count,
                   (unsigned long)worn_bad_count,
                   (unsigned long)(factory_bad_count + worn_bad_count));
    }

    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_scan_bad, __cmd_nand_scan_bad, scan all blocks for bad marks);

/**
 * @brief Shell command: debug factory-marker reads around suspect blocks.
 *
 * Usage: nand_marker_probe [start_block] [count]
 *
 * This diagnostic goes through the DRV marker adapter used by BBM validation.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_marker_probe(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t start_block;
    uint32_t count;
    uint32_t i;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_select 1 first.\n");
        return -1;
    }

    start_block = (argc >= 2) ? (uint32_t)strtoul(argv[1], NULL, 0) : 120u;
    count = (argc >= 3) ? (uint32_t)strtoul(argv[2], NULL, 0) : 16u;
    if ((count == 0u) || (start_block >= params->base.block_count))
    {
        rt_kprintf("Usage: nand_marker_probe [start_block] [count]\n");
        return -1;
    }
    if ((start_block + count) > params->base.block_count)
    {
        count = params->base.block_count - start_block;
    }

    rt_kprintf("block row0 page0[0..7] page1[0..7] off0 off800 off801 state\n");
    for (i = 0u; i < count; ++i)
    {
        uint32_t block = start_block + i;
        uint8_t page0[8];
        uint8_t page1[8];
        uint8_t off0[4];
        uint8_t off800[4];
        uint8_t off801[4];
        int32_t s0;
        int32_t s1;
        int32_t s2;
        int32_t s3;
        int32_t s4;
        int32_t bad;

        memset(page0, 0, sizeof(page0));
        memset(page1, 0, sizeof(page1));
        memset(off0, 0, sizeof(off0));
        memset(off800, 0, sizeof(off800));
        memset(off801, 0, sizeof(off801));

        s0 = flash_drv_debug_read_bbm_marker(block, 0u, 0u, page0, sizeof(page0));
        s1 = flash_drv_debug_read_bbm_marker(block, 1u, 0u, page1, sizeof(page1));
        s2 = flash_drv_read_page(block * params->base.pages_per_block, 0u, off0, sizeof(off0));
        s3 = flash_drv_read_page(block * params->base.pages_per_block, 0x800u, off800, sizeof(off800));
        s4 = flash_drv_read_page(block * params->base.pages_per_block, 0x801u, off801, sizeof(off801));
        bad = flash_drv_is_bad_block(block);

        rt_kprintf("%lu 0x%04lX ",
                   (unsigned long)block,
                   (unsigned long)(block * params->base.pages_per_block));
        if (s0 == FLASH_STATUS_OK)
        {
            rt_kprintf("%02X %02X %02X %02X %02X %02X %02X %02X ",
                       page0[0], page0[1], page0[2], page0[3],
                       page0[4], page0[5], page0[6], page0[7]);
        }
        else
        {
            rt_kprintf("p0_err=%d ", (int)s0);
        }
        if (s1 == FLASH_STATUS_OK)
        {
            rt_kprintf("%02X %02X %02X %02X %02X %02X %02X %02X ",
                       page1[0], page1[1], page1[2], page1[3],
                       page1[4], page1[5], page1[6], page1[7]);
        }
        else
        {
            rt_kprintf("p1_err=%d ", (int)s1);
        }
        rt_kprintf("main0=");
        if (s2 == FLASH_STATUS_OK)
        {
            rt_kprintf("%02X%02X%02X%02X ", off0[0], off0[1], off0[2], off0[3]);
        }
        else
        {
            rt_kprintf("err%d ", (int)s2);
        }
        rt_kprintf("main800=");
        if (s3 == FLASH_STATUS_OK)
        {
            rt_kprintf("%02X%02X%02X%02X ", off800[0], off800[1], off800[2], off800[3]);
        }
        else
        {
            rt_kprintf("err%d ", (int)s3);
        }
        rt_kprintf("main801=");
        if (s4 == FLASH_STATUS_OK)
        {
            rt_kprintf("%02X%02X%02X%02X ", off801[0], off801[1], off801[2], off801[3]);
        }
        else
        {
            rt_kprintf("err%d ", (int)s4);
        }
        rt_kprintf("bad=%d\n", (int)bad);
    }

    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_marker_probe, __cmd_nand_marker_probe, debug NAND factory markers);

/* ================================================================== */
/* NAND BBM test / diagnostic commands                                 */
/* ================================================================== */

/**
 * @brief Print BBM block state as a human-readable string.
 *
 * @param state Block state enum value.
 * @return String representation.
 */
static const char *nand_bbm_state_str(flash_nand_bbm_block_state_t state)
{
    switch (state)
    {
    case FLASH_NAND_BBM_BLOCK_GOOD:         return "GOOD";
    case FLASH_NAND_BBM_BLOCK_FACTORY_BAD:  return "FACTORY_BAD";
    case FLASH_NAND_BBM_BLOCK_WORN_BAD:     return "WORN_BAD";
    case FLASH_NAND_BBM_BLOCK_RESERVED:     return "RESERVED";
    default:                                return "UNKNOWN";
    }
}

/**
 * @brief Shell command: list NAND block states with UUID.
 *
 * Usage: nand_bad_list [all|bad|factory|worn|<pba>]
 *
 * Prints flash UUID, then lists block states from the BBM layer.
 * Without arguments, lists only non-GOOD blocks.
 * "all" lists every block.
 * "bad" lists both factory and worn bad blocks.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_bad_list(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t block;
    uint32_t factory_count;
    uint32_t worn_count;
    uint32_t reserved_count;
    uint32_t good_count;
    uint8_t uuid_buf[FLASH_UUID_MAX_LEN];
    int32_t status;
    int show_all;
    int show_bad;
    int show_factory;
    int show_worn;
    uint32_t single_pba;
    int single_mode;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }

    show_all = (argc >= 2) && (rt_strcmp(argv[1], "all") == 0);
    show_bad = (argc >= 2) && (rt_strcmp(argv[1], "bad") == 0);
    show_factory = (argc >= 2) && (rt_strcmp(argv[1], "factory") == 0);
    show_worn = (argc >= 2) && (rt_strcmp(argv[1], "worn") == 0);
    single_mode = (argc >= 2) && !show_all && !show_bad && !show_factory && !show_worn;
    single_pba = single_mode ? (uint32_t)strtoul(argv[1], NULL, 0) : 0u;

    if (single_mode && single_pba >= params->base.block_count)
    {
        rt_kprintf("PBA %lu out of range (max %lu)\n",
                   (unsigned long)single_pba,
                   (unsigned long)(params->base.block_count - 1u));
        return -1;
    }

    /* Print UUID */
    status = flash_read_uuid(uuid_buf, sizeof(uuid_buf));
    if (status == FLASH_STATUS_OK)
    {
        rt_kprintf("UUID: ");
        print_uuid(uuid_buf,
                   params->base.uuid_size > 0u ? params->base.uuid_size : 8u);
    }

    rt_kprintf("BlockCount: %lu\n", (unsigned long)params->base.block_count);

    factory_count = 0u;
    worn_count = 0u;
    reserved_count = 0u;
    good_count = 0u;

#if CONFIG_FLASH_ENABLE_BBM
    {
        flash_nand_bbm_debug_t debug;
        uint32_t remap_lba;
        uint32_t remap_pba;
        int has_remap;

        memset(&debug, 0, sizeof(debug));
        flash_nand_bbm_get_debug(&debug);

        rt_kprintf("%-6s %-12s %s\n", "PBA", "State", "Remap");
        rt_kprintf("------ ------------ -----\n");

        for (block = 0u; block < params->base.block_count; ++block)
        {
            flash_nand_bbm_block_state_t state;

            if (flash_nand_bbm_get_block_state(block, &state) != FLASH_STATUS_OK)
            {
                continue;
            }

            /* Apply filter */
            if (!show_all && !single_mode)
            {
                if (!show_bad && !show_factory && !show_worn)
                {
                    /* Default: show only non-GOOD blocks */
                    if (state == FLASH_NAND_BBM_BLOCK_GOOD)
                    {
                        ++good_count;
                        continue;
                    }
                }
                else if (show_bad)
                {
                    if (state != FLASH_NAND_BBM_BLOCK_FACTORY_BAD &&
                        state != FLASH_NAND_BBM_BLOCK_WORN_BAD)
                    {
                        continue;
                    }
                }
                else if (show_factory &&
                         state != FLASH_NAND_BBM_BLOCK_FACTORY_BAD)
                {
                    continue;
                }
                else if (show_worn &&
                         state != FLASH_NAND_BBM_BLOCK_WORN_BAD)
                {
                    continue;
                }
            }

            if (single_mode && block != single_pba)
            {
                continue;
            }

            /* Count */
            switch (state)
            {
            case FLASH_NAND_BBM_BLOCK_GOOD:         ++good_count; break;
            case FLASH_NAND_BBM_BLOCK_FACTORY_BAD:  ++factory_count; break;
            case FLASH_NAND_BBM_BLOCK_WORN_BAD:     ++worn_count; break;
            case FLASH_NAND_BBM_BLOCK_RESERVED:     ++reserved_count; break;
            default: break;
            }

            /* Check remap */
            has_remap = 0;
            remap_lba = 0u;
            remap_pba = 0u;

            /* Scan remap entries: is this PBA a remap target? */
            {
                uint32_t lba;
                uint32_t total = debug.pool_start > params->base.block_count ?
                    0u : debug.pool_start;
                for (lba = 0u; lba < total; ++lba)
                {
                    uint32_t phys;
                    if (flash_nand_bbm_get_physical_block(lba, &phys) == FLASH_STATUS_OK &&
                        phys == block && phys != lba)
                    {
                        has_remap = 1;
                        remap_lba = lba;
                        remap_pba = phys;
                        break;
                    }
                }
            }

            /* Print */
            rt_kprintf("%-6lu %-12s",
                       (unsigned long)block, nand_bbm_state_str(state));
            if (has_remap)
            {
                rt_kprintf(" LBA=%lu -> PBA=%lu", (unsigned long)remap_lba,
                           (unsigned long)remap_pba);
            }
            else if (state == FLASH_NAND_BBM_BLOCK_RESERVED)
            {
                if (block == debug.bbt_block[0])
                {
                    rt_kprintf(" BBT copy0 seq=%lu",
                               (unsigned long)debug.bbt_sequence);
                }
                else if (block == debug.bbt_block[1])
                {
                    rt_kprintf(" BBT copy1 seq=%lu",
                               (unsigned long)debug.bbt_sequence);
                }
                else if (block >= debug.pool_start &&
                         block < (debug.pool_start + debug.pool_size))
                {
                    rt_kprintf(" remap pool");
                }
            }
            rt_kprintf("\n");

            if (single_mode)
            {
                break;
            }
        }
    }
#else
    rt_kprintf("BBM is disabled in this build.\n");
    return -1;
#endif

    rt_kprintf("------ ------------ -----\n");
    rt_kprintf("Summary: GOOD=%lu FACTORY_BAD=%lu WORN_BAD=%lu RESERVED=%lu total=%lu\n",
               (unsigned long)good_count,
               (unsigned long)factory_count,
               (unsigned long)worn_count,
               (unsigned long)reserved_count,
               (unsigned long)params->base.block_count);

    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_bad_list, __cmd_nand_bad_list, list NAND block BBM states);

/**
 * @brief Shell command: backup current factory bad block list.
 *
 * Usage: nand_bad_backup
 *
 * Saves all current FACTORY_BAD PBAs into a RAM buffer for later
 * restore comparison.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_bad_backup(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t block;
    uint32_t count;

    (void)argc;
    (void)argv;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }

    nand_bad_backup_clear();
    count = 0u;

#if CONFIG_FLASH_ENABLE_BBM
    for (block = 0u; block < params->base.block_count; ++block)
    {
        flash_nand_bbm_block_state_t state;
        if (flash_nand_bbm_get_block_state(block, &state) != FLASH_STATUS_OK)
        {
            continue;
        }
        if (state != FLASH_NAND_BBM_BLOCK_FACTORY_BAD)
        {
            continue;
        }
        if (count >= NAND_BAD_BACKUP_MAX)
        {
            rt_kprintf("Backup buffer full at %lu entries.\n",
                       (unsigned long)NAND_BAD_BACKUP_MAX);
            return -1;
        }
        g_nand_bad_backup[count++] = block;
    }
#else
    rt_kprintf("BBM is disabled in this build.\n");
    return -1;
#endif

    g_nand_bad_backup_count = count;
    rt_kprintf("nand_bad_backup: saved %lu factory bad blocks\n",
               (unsigned long)count);
    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_bad_backup, __cmd_nand_bad_backup, backup factory bad block list);

/**
 * @brief Shell command: show backed-up factory bad block list.
 *
 * Usage: nand_bad_backup_show
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_bad_backup_show(int argc, char **argv)
{
    uint32_t i;

    (void)argc;
    (void)argv;

    if (g_nand_bad_backup_count == 0u)
    {
        rt_kprintf("No backup. Run nand_bad_backup first.\n");
        return -1;
    }

    rt_kprintf("Backed-up factory bad blocks (%lu):\n",
               (unsigned long)g_nand_bad_backup_count);
    for (i = 0u; i < g_nand_bad_backup_count; ++i)
    {
        rt_kprintf("  PBA=%lu\n", (unsigned long)g_nand_bad_backup[i]);
    }
    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_bad_backup_show, __cmd_nand_bad_backup_show, show backed-up factory bad list);

/**
 * @brief Shell command: restore factory bad blocks to backed-up state.
 *
 * Usage: nand_bad_restore [dry-run]
 *
 * Compares current block states against the backup:
 * - Blocks that are now FACTORY_BAD but weren't before: erase to restore.
 * - Blocks that were backed up but are no longer bad: mark bad.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_bad_restore(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t block;
    int32_t status;
    int dry_run;
    uint32_t erased;
    uint32_t marked;
    uint32_t errors;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }
    if (g_nand_bad_backup_count == 0u)
    {
        rt_kprintf("No backup. Run nand_bad_backup first.\n");
        return -1;
    }

    dry_run = (argc >= 2) && (rt_strcmp(argv[1], "dry-run") == 0);
    if (dry_run)
    {
        rt_kprintf("DRY-RUN: no physical changes will be made.\n");
    }

    erased = 0u;
    marked = 0u;
    errors = 0u;

#if CONFIG_FLASH_ENABLE_BBM
    /* Step 1: Find blocks that are now bad but weren't in backup, erase them */
    rt_kprintf("--- Restoring extra bad blocks ---\n");
    for (block = 0u; block < params->base.block_count; ++block)
    {
        flash_nand_bbm_block_state_t state;
        if (flash_nand_bbm_get_block_state(block, &state) != FLASH_STATUS_OK)
        {
            continue;
        }
        if (state == FLASH_NAND_BBM_BLOCK_FACTORY_BAD &&
            !nand_bad_backup_contains(block))
        {
            rt_kprintf("  PBA=%lu: extra bad block -> erasing", (unsigned long)block);
            if (!dry_run)
            {
                status = flash_nand_bbm_physical_erase_block(block);
                rt_kprintf(" status=%d", (int)status);
                if (status == FLASH_STATUS_OK)
                {
                    ++erased;
                    rt_kprintf(" OK\n");
                }
                else
                {
                    ++errors;
                    rt_kprintf(" FAIL\n");
                }
            }
            else
            {
                rt_kprintf(" (dry-run)\n");
                ++erased;
            }
        }
    }

    /* Step 2: Find blocks that were backed up but are no longer bad, mark bad */
    rt_kprintf("--- Restoring missing bad marks ---\n");
    {
        uint32_t i;
        for (i = 0u; i < g_nand_bad_backup_count; ++i)
        {
            block = g_nand_bad_backup[i];
            {
                flash_nand_bbm_block_state_t state;
                if (flash_nand_bbm_get_block_state(block, &state) == FLASH_STATUS_OK &&
                    state != FLASH_NAND_BBM_BLOCK_FACTORY_BAD)
                {
                    rt_kprintf("  PBA=%lu: missing bad mark -> marking", (unsigned long)block);
                    if (!dry_run)
                    {
                        status = flash_drv_mark_bad_block(block);
                        rt_kprintf(" status=%d", (int)status);
                        if (status == FLASH_STATUS_OK)
                        {
                            ++marked;
                            rt_kprintf(" OK\n");
                        }
                        else
                        {
                            ++errors;
                            rt_kprintf(" FAIL\n");
                        }
                    }
                    else
                    {
                        rt_kprintf(" (dry-run)\n");
                        ++marked;
                    }
                }
            }
        }
    }
#else
    rt_kprintf("BBM is disabled in this build.\n");
    return -1;
#endif

    rt_kprintf("nand_bad_restore: erased=%lu marked=%lu errors=%lu %s\n",
               (unsigned long)erased, (unsigned long)marked,
               (unsigned long)errors,
               dry_run ? "(dry-run)" : "");
    return (errors > 0u) ? -1 : 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_bad_restore, __cmd_nand_bad_restore, restore factory bad blocks from backup);

/**
 * @brief Shell command: rebuild BBT from scratch.
 *
 * Usage: nand_bbt_rebuild [dry-run]
 *
 * Reinitializes the BBM layer, rescanning all blocks and persisting
 * a fresh BBT. With "dry-run", scans but does not write to flash.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_bbt_rebuild(int argc, char **argv)
{
    const flash_context_t *params;
    int32_t status;
    int dry_run;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }

    dry_run = (argc >= 2) && (rt_strcmp(argv[1], "dry-run") == 0);

#if CONFIG_FLASH_ENABLE_BBM
    if (dry_run)
    {
        rt_kprintf("DRY-RUN: scanning blocks without writing BBT...\n");
        /* Dry-run: just rescan BBT blocks via DRV layer */
        {
            flash_nand_bbm_debug_t debug;
            uint32_t block;
            uint32_t bad_count = 0u;
            uint32_t bbt_window_start = params->base.block_count;
            uint32_t bbt_good = 0u;

            memset(&debug, 0, sizeof(debug));
            flash_nand_bbm_get_debug(&debug);

            for (block = params->base.block_count; block-- > 0u; )
            {
                int32_t is_bad = flash_drv_is_bad_block(block);
                if (is_bad > 0)
                {
                    ++bad_count;
                    continue;
                }
                if (bbt_good < CONFIG_FLASH_BBM_BBT_WINDOW_SIZE)
                {
                    ++bbt_good;
                    bbt_window_start = block;
                }
            }

            rt_kprintf("dry-run: total_blocks=%lu bad=%lu bbt_window_start=%lu "
                       "bbt_window_size=%lu pool_size=%lu\n",
                       (unsigned long)params->base.block_count,
                       (unsigned long)bad_count,
                       (unsigned long)bbt_window_start,
                       (unsigned long)bbt_good,
                       (unsigned long)(debug.pool_size > 0u ? debug.pool_size :
                                        CONFIG_FLASH_BBM_REMAP_POOL_MIN));
        }
        return 0;
    }

    rt_kprintf("Rebuilding BBT...\n");
    status = flash_nand_bbm_reinit();
    rt_kprintf("nand_bbt_rebuild status=%d\n", (int)status);
    if (status == FLASH_STATUS_OK)
    {
        flash_nand_bbm_debug_t debug;
        memset(&debug, 0, sizeof(debug));
        flash_nand_bbm_get_debug(&debug);
        rt_kprintf("BBT rebuilt: seq=%lu bbt[0]=%lu bbt[1]=%lu "
                   "pool_start=%lu pool_size=%lu\n",
                   (unsigned long)debug.bbt_sequence,
                   (unsigned long)debug.bbt_block[0],
                   (unsigned long)debug.bbt_block[1],
                   (unsigned long)debug.pool_start,
                   (unsigned long)debug.pool_size);
        return 0;
    }
    return -1;
#else
    (void)dry_run;
    rt_kprintf("BBM is disabled in this build.\n");
    return -1;
#endif
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_bbt_rebuild, __cmd_nand_bbt_rebuild, rebuild NAND BBT from scratch);

/**
 * @brief Shell command: show detailed BBT layout and status.
 *
 * Usage: nand_bbt_info [remap|pool|bbt]
 *
 * Prints BBT window range, active copies, sequence, remap table,
 * replacement pool status, and bad block counts.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_bbt_info(int argc, char **argv)
{
    const flash_context_t *params;
    uint8_t uuid_buf[FLASH_UUID_MAX_LEN];
    int32_t status;
    const char *filter;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }

    filter = (argc >= 2) ? argv[1] : "";

    /* Print UUID */
    status = flash_read_uuid(uuid_buf, sizeof(uuid_buf));
    if (status == FLASH_STATUS_OK)
    {
        rt_kprintf("UUID: ");
        print_uuid(uuid_buf,
                   params->base.uuid_size > 0u ? params->base.uuid_size : 8u);
    }

#if CONFIG_FLASH_ENABLE_BBM
    {
        flash_nand_bbm_debug_t debug;

        memset(&debug, 0, sizeof(debug));
        flash_nand_bbm_get_debug(&debug);

        if (debug.bbt_sequence == 0u)
        {
            rt_kprintf("BBT not initialized.\n");
            return -1;
        }

        if (filter[0] == '\0' || rt_strcmp(filter, "bbt") == 0)
        {
            rt_kprintf("=== BBT Layout ===\n");
            rt_kprintf("Total blocks:    %lu\n",
                       (unsigned long)params->base.block_count);
            rt_kprintf("Logical blocks:  %lu\n",
                       (unsigned long)params->bbm.logical_block_count);
            rt_kprintf("BBT window size: %lu\n",
                       (unsigned long)CONFIG_FLASH_BBM_BBT_WINDOW_SIZE);
            rt_kprintf("BBT sequence:    %lu\n",
                       (unsigned long)debug.bbt_sequence);
            rt_kprintf("BBT slot 0:      PBA=%lu\n",
                       (unsigned long)debug.bbt_block[0]);
            rt_kprintf("BBT slot 1:      PBA=%lu\n",
                       (unsigned long)debug.bbt_block[1]);
        }

        if (filter[0] == '\0' || rt_strcmp(filter, "pool") == 0)
        {
            rt_kprintf("=== Remap Pool ===\n");
            rt_kprintf("Pool start:      PBA=%lu\n",
                       (unsigned long)debug.pool_start);
            rt_kprintf("Pool size:       %lu\n",
                       (unsigned long)debug.pool_size);
            rt_kprintf("Pool consumed:   %lu\n",
                       (unsigned long)debug.pool_consumed);
            rt_kprintf("Pool free:       %lu\n",
                       (unsigned long)debug.pool_free_count);
            rt_kprintf("Remap entries:   %lu\n",
                       (unsigned long)debug.remap_items);
        }

        if (filter[0] == '\0' || rt_strcmp(filter, "remap") == 0)
        {
            uint32_t lba;

            rt_kprintf("=== Remap Table (LBA -> PBA) ===\n");
            if (debug.remap_items == 0u)
            {
                rt_kprintf("  (no remaps - all LBA=PBA)\n");
            }
            else
            {
                for (lba = 0u; lba < debug.pool_start; ++lba)
                {
                    uint32_t phys;
                    if (flash_nand_bbm_get_physical_block(lba, &phys) == FLASH_STATUS_OK &&
                        phys != lba)
                    {
                        rt_kprintf("  LBA=%lu -> PBA=%lu\n",
                                   (unsigned long)lba, (unsigned long)phys);
                    }
                }
            }
        }

        rt_kprintf("=== Counts ===\n");
        rt_kprintf("Factory bad:     %lu\n",
                   (unsigned long)debug.factory_bad_count);
        rt_kprintf("Worn bad:        %lu\n",
                   (unsigned long)debug.worn_bad_count);
    }
#else
    rt_kprintf("BBM is disabled in this build.\n");
    return -1;
#endif

    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_bbt_info, __cmd_nand_bbt_info, show NAND BBT layout and status);

/**
 * @brief Shell command: read and hexdump a raw physical block page.
 *
 * Usage: nand_block_read <pba> [page] [len]
 *   pba:  physical block index (0-based)
 *   page: page within block (default 0)
 *   len:  bytes to read (default 256, max page_size)
 *
 * Reads the specified page via flash_drv_read_page and prints a hex dump.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_block_read(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t pba;
    uint32_t page;
    uint32_t len;
    uint32_t page_index;
    int32_t status;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }

    if (argc < 2)
    {
        rt_kprintf("Usage: nand_block_read <pba> [page] [len]\n");
        rt_kprintf("  pba:  physical block index\n");
        rt_kprintf("  page: page within block (default 0)\n");
        rt_kprintf("  len:  bytes to read (default 256)\n");
        return -1;
    }

    pba = (uint32_t)strtoul(argv[1], NULL, 0);
    page = (argc >= 3) ? (uint32_t)strtoul(argv[2], NULL, 0) : 0u;
    len = (argc >= 4) ? (uint32_t)strtoul(argv[3], NULL, 0) : 256u;

    if (pba >= params->base.block_count)
    {
        rt_kprintf("PBA %lu out of range (max %lu)\n",
                   (unsigned long)pba,
                   (unsigned long)(params->base.block_count - 1u));
        return -1;
    }
    if (page >= params->base.pages_per_block)
    {
        rt_kprintf("Page %lu out of range (max %lu)\n",
                   (unsigned long)page,
                   (unsigned long)(params->base.pages_per_block - 1u));
        return -1;
    }
    if (len > params->base.page_size)
    {
        len = params->base.page_size;
    }

    page_index = pba * params->base.pages_per_block + page;
    status = flash_drv_read_page(page_index, 0u, NandFlashBuffer, params->base.page_size);
    if (status == FLASH_STATUS_OK)
    {
        rt_kprintf("nand_block_read pba=%lu page=%lu (page_index=%lu):\n",
                   (unsigned long)pba, (unsigned long)page,
                   (unsigned long)page_index);
        hexdump(NandFlashBuffer, 0u, len);
    }
    else
    {
        rt_kprintf("nand_block_read pba=%lu page=%lu status=%d\n",
                   (unsigned long)pba, (unsigned long)page, (int)status);
        return -1;
    }

    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_block_read, __cmd_nand_block_read, read and dump raw NAND block page);

/**
 * @brief Shell command: program one raw NAND page.
 *
 * Usage: nand_page_write <pba> <page> <hex_string>
 *   pba:        physical block index (0-based)
 *   page:       page within block (0..63)
 *   hex_string: hex bytes to write (e.g. "41424344")
 *
 * The remaining page bytes are filled with 0xFF. Intended for diagnostic /
 * fault-injection testing.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_page_write(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t pba;
    uint32_t page;
    uint32_t page_index;
    uint32_t data_len;
    int32_t status;
    const char *hex_str;
    uint32_t hex_len;
    uint32_t i;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }
    if (argc < 4)
    {
        rt_kprintf("Usage: nand_page_write <pba> <page> <hex_string>\n");
        rt_kprintf("  hex_string: e.g. 41424344 for ABCD\n");
        return -1;
    }

    pba  = (uint32_t)strtoul(argv[1], NULL, 0);
    page = (uint32_t)strtoul(argv[2], NULL, 0);
    hex_str = argv[3];

    if (pba >= params->base.block_count)
    {
        rt_kprintf("PBA %lu out of range\n", (unsigned long)pba);
        return -1;
    }
    if (page >= params->base.pages_per_block)
    {
        rt_kprintf("Page %lu out of range\n", (unsigned long)page);
        return -1;
    }

    /* Fill buffer with 0xFF, then overlay user bytes from hex string */
    memset(NandFlashBuffer, 0xFF, params->base.page_size);
    hex_len = (uint32_t)rt_strlen(hex_str);
    data_len = hex_len / 2u;
    if (data_len > params->base.page_size)
    {
        data_len = params->base.page_size;
    }
    for (i = 0u; i < data_len; ++i)
    {
        char byte_str[3];
        byte_str[0] = hex_str[i * 2u];
        byte_str[1] = hex_str[i * 2u + 1u];
        byte_str[2] = '\0';
        NandFlashBuffer[i] = (uint8_t)strtoul(byte_str, NULL, 16);
    }

    page_index = pba * params->base.pages_per_block + page;
    status = flash_drv_prog_page(page_index, NandFlashBuffer, params->base.page_size);
    rt_kprintf("nand_page_write pba=%lu page=%lu page_index=%lu bytes=%lu status=%d\n",
               (unsigned long)pba, (unsigned long)page,
               (unsigned long)page_index, (unsigned long)data_len, (int)status);
    return (status == FLASH_STATUS_OK) ? 0 : -1;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_page_write, __cmd_nand_page_write, program raw NAND page);

/**
 * @brief Shell command: mark a range of NAND blocks as bad.
 *
 * Usage: nand_mark_bad_range <start_pba> <count>
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_nand_mark_bad_range(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t start;
    uint32_t count;
    uint32_t i;
    int32_t status;
    int failures;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }
    if (argc < 3)
    {
        rt_kprintf("Usage: nand_mark_bad_range <start_pba> <count>\n");
        return -1;
    }

    start = (uint32_t)strtoul(argv[1], NULL, 0);
    count = (uint32_t)strtoul(argv[2], NULL, 0);

    if ((start + count) > params->base.block_count)
    {
        rt_kprintf("Range [%lu, %lu) exceeds block count %lu\n",
                   (unsigned long)start,
                   (unsigned long)(start + count),
                   (unsigned long)params->base.block_count);
        return -1;
    }

    failures = 0;
    for (i = 0u; i < count; ++i)
    {
        status = flash_drv_mark_bad_block(start + i);
        if (status != FLASH_STATUS_OK)
        {
            rt_kprintf("pba=%lu mark_bad FAIL status=%d\n",
                       (unsigned long)(start + i), (int)status);
            ++failures;
        }
    }

    rt_kprintf("nand_mark_bad_range: %lu/%lu blocks marked\n",
               (unsigned long)(count - failures), (unsigned long)count);
    return (failures > 0u) ? -1 : 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_nand_mark_bad_range, __cmd_nand_mark_bad_range, mark range of NAND blocks as factory-bad);

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
/**
 * @brief Shell command: mark one mock physical block as bad.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector: flash_mock_mark_bad <pba>.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_mock_mark_bad(int argc, char **argv)
{
    uint32_t block;
    int32_t status;

    if (argc < 2)
    {
        rt_kprintf("Usage: flash_mock_mark_bad <pba>\n");
        return -1;
    }

    block = (uint32_t)strtoul(argv[1], NULL, 0);
    status = flash_drv_mock_mark_bad_block(block);
    rt_kprintf("flash_mock_mark_bad pba=%lu status=%d\n",
               (unsigned long)block, (int)status);
    return (status == FLASH_STATUS_OK) ? 0 : -1;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_mock_mark_bad, __cmd_flash_mock_mark_bad, mark mock NAND block bad);

/**
 * @brief Shell command: run a compact NAND BBM P0 smoke test.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector, unused.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_bbm_p0(int argc, char **argv)
{
    const flash_context_t *params;
    uint8_t buf[16];
    uint32_t last_addr;
    int32_t status;

    (void)argc;
    (void)argv;

    status = flash_init(FLASH_ID_1);
    if (status != FLASH_STATUS_OK)
    {
        rt_kprintf("BBM_P0 INIT-01 FAIL status=%d\n", (int)status);
        return -1;
    }

    params = flash_get_params();
    if ((params == 0) ||
        (params->base.type != FLASH_TYPE_NAND) ||
        (params->bbm.logical_block_count != 48u) ||
        (params->bbm.remap_pool_count < 8u) ||
        (params->bbm.free_remap_count < 8u) ||
        (params->bbm.factory_bad_count != 1u))
    {
        rt_kprintf("BBM_P0 INIT-01 FAIL params\n");
        return -1;
    }
    rt_kprintf("BBM_P0 INIT-01 PASS\n");

    status = flash_write(0u, (const uint8_t *)"ABCD1234", 8u);
    if (status != FLASH_STATUS_OK)
    {
        rt_kprintf("BBM_P0 WRITE-01 FAIL status=%d\n", (int)status);
        return -1;
    }
    memset(buf, 0, sizeof(buf));
    status = flash_read(0u, buf, 8u);
    if ((status != FLASH_STATUS_OK) || (memcmp(buf, "ABCD1234", 8u) != 0))
    {
        rt_kprintf("BBM_P0 READ-01 FAIL status=%d\n", (int)status);
        return -1;
    }
    rt_kprintf("BBM_P0 READ-01 PASS\n");
    rt_kprintf("BBM_P0 WRITE-01 PASS\n");

    status = flash_erase(0u, params->base.block_size);
    if (status != FLASH_STATUS_OK)
    {
        rt_kprintf("BBM_P0 ERASE-01 FAIL status=%d\n", (int)status);
        return -1;
    }
    memset(buf, 0, sizeof(buf));
    status = flash_read(0u, buf, sizeof(buf));
    if ((status != FLASH_STATUS_OK) || (buf[0] != 0xFFu) || (buf[15] != 0xFFu))
    {
        rt_kprintf("BBM_P0 ERASE-01 VERIFY FAIL status=%d\n", (int)status);
        return -1;
    }
    rt_kprintf("BBM_P0 ERASE-01 PASS\n");

    last_addr = params->bbm.logical_capacity - 16u;
    status = flash_write(last_addr, (const uint8_t *)"LAST_BLOCK_TEST!", 16u);
    if (status != FLASH_STATUS_OK)
    {
        rt_kprintf("BBM_P0 EDGE-02 FAIL status=%d\n", (int)status);
        return -1;
    }
    memset(buf, 0, sizeof(buf));
    status = flash_read(last_addr, buf, 16u);
    if ((status != FLASH_STATUS_OK) || (memcmp(buf, "LAST_BLOCK_TEST!", 16u) != 0))
    {
        rt_kprintf("BBM_P0 EDGE-02 VERIFY FAIL status=%d\n", (int)status);
        return -1;
    }
    rt_kprintf("BBM_P0 EDGE-02 PASS\n");
    rt_kprintf("BBM_P0 ALL PASS\n");
    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_bbm_p0, __cmd_flash_bbm_p0, run NAND BBM P0 smoke test);

#if CONFIG_FLASH_ENABLE_MOCK_BACKEND
static uint8_t g_bbm_test_buf[CONFIG_FLASH_MOCK_BLOCK_SIZE * 3u];
static uint8_t g_bbm_test_ref[CONFIG_FLASH_MOCK_BLOCK_SIZE * 3u];
static flash_nand_bbm_debug_t g_bbm_test_debug;

static void bbm_test_fill_config(const flash_base_param_t *base, flash_nand_bbm_config_t *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    cfg->total_blocks = base->block_count;
    cfg->pages_per_block = base->pages_per_block;
    cfg->page_data_size = base->page_size;
    cfg->remap_pool_min = (uint8_t)CONFIG_FLASH_BBM_REMAP_POOL_MIN;
}

static void bbm_test_fill_params(const flash_base_param_t *base, flash_bbm_param_t *bbm)
{
    memset(bbm, 0, sizeof(*bbm));
    memset(&g_bbm_test_debug, 0, sizeof(g_bbm_test_debug));
    flash_nand_bbm_get_debug(&g_bbm_test_debug);
    bbm->logical_block_count = flash_nand_bbm_get_capacity();
    bbm->logical_capacity = bbm->logical_block_count * base->block_size;
    bbm->remap_pool_start = g_bbm_test_debug.pool_start;
    bbm->remap_pool_count = g_bbm_test_debug.pool_size;
    bbm->free_remap_count = g_bbm_test_debug.pool_free_count;
    bbm->factory_bad_count = g_bbm_test_debug.factory_bad_count;
    bbm->worn_bad_count = g_bbm_test_debug.worn_bad_count;
}

static int32_t bbm_test_init_api(flash_id_t id, flash_base_param_t *base, flash_bbm_param_t *bbm)
{
    flash_nand_bbm_config_t cfg;
    int32_t status;

    if ((base == 0) || (bbm == 0))
    {
        return FLASH_STATUS_EINVAL;
    }

    status = flash_drv_init(id, base);
    if (status != FLASH_STATUS_OK)
    {
        return status;
    }
    if (base->type != FLASH_TYPE_NAND)
    {
        return FLASH_STATUS_ENOTSUP;
    }

    bbm_test_fill_config(base, &cfg);
    status = flash_nand_bbm_init(&cfg);
    if (status == FLASH_STATUS_OK)
    {
        bbm_test_fill_params(base, bbm);
    }
    return status;
}

static int32_t bbm_test_read_api(uint32_t addr, uint8_t *data, uint32_t len)
{
    const flash_info_t *info = flash_drv_get_info();
    uint32_t capacity = flash_nand_bbm_get_capacity();
    uint32_t block_size;
    uint32_t lba;
    uint32_t offset;
    uint32_t chunk;
    int32_t status;

    if (info == 0)
    {
        return FLASH_STATUS_EPERM;
    }
    if ((data == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    block_size = info->block_size;
    capacity *= block_size;
    if ((len > 0u) && ((addr >= capacity) || ((capacity - addr) < len)))
    {
        return FLASH_STATUS_EINVAL;
    }

    while (len > 0u)
    {
        lba = addr / block_size;
        offset = addr % block_size;
        chunk = block_size - offset;
        if (chunk > len)
        {
            chunk = len;
        }

        if ((offset == 0u) && (chunk == block_size))
        {
            status = flash_nand_bbm_read(lba, data, 1u);
        }
        else
        {
            status = flash_nand_bbm_read(lba, NandFlashBuffer, 1u);
            if (status == FLASH_STATUS_OK)
            {
                memmove(data, &NandFlashBuffer[offset], chunk);
            }
        }
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        addr += chunk;
        data += chunk;
        len -= chunk;
    }

    return FLASH_STATUS_OK;
}

static int32_t bbm_test_write_api(uint32_t addr, const uint8_t *data, uint32_t len)
{
    const flash_info_t *info = flash_drv_get_info();
    uint32_t capacity = flash_nand_bbm_get_capacity();
    uint32_t block_size;
    uint32_t lba;
    uint32_t offset;
    uint32_t chunk;
    int32_t status;

    if (info == 0)
    {
        return FLASH_STATUS_EPERM;
    }
    if ((data == 0) && (len > 0u))
    {
        return FLASH_STATUS_EINVAL;
    }
    block_size = info->block_size;
    capacity *= block_size;
    if ((len > 0u) && ((addr >= capacity) || ((capacity - addr) < len)))
    {
        return FLASH_STATUS_EINVAL;
    }

    while (len > 0u)
    {
        lba = addr / block_size;
        offset = addr % block_size;
        chunk = block_size - offset;
        if (chunk > len)
        {
            chunk = len;
        }

        if ((offset == 0u) && (chunk == block_size))
        {
            status = flash_nand_bbm_write(lba, data, 1u);
        }
        else
        {
            status = flash_nand_bbm_read(lba, NandFlashBuffer, 1u);
            if (status == FLASH_STATUS_OK)
            {
                memcpy(&NandFlashBuffer[offset], data, chunk);
                status = flash_nand_bbm_write(lba, NandFlashBuffer, 1u);
            }
        }
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        addr += chunk;
        data += chunk;
        len -= chunk;
    }

    return FLASH_STATUS_OK;
}

static int32_t bbm_test_erase_api(uint32_t addr, uint32_t size)
{
    const flash_info_t *info = flash_drv_get_info();
    uint32_t capacity = flash_nand_bbm_get_capacity();
    uint32_t block_size;
    uint32_t erase_start;
    uint32_t erase_end;

    if (info == 0)
    {
        return FLASH_STATUS_EPERM;
    }
    if (size == 0u)
    {
        return FLASH_STATUS_OK;
    }
    block_size = info->block_size;
    capacity *= block_size;
    if ((addr >= capacity) || ((capacity - addr) < size))
    {
        return FLASH_STATUS_EINVAL;
    }

    erase_start = (addr / block_size) * block_size;
    erase_end = ((addr + size + block_size - 1u) / block_size) * block_size;
    return flash_nand_bbm_erase(erase_start / block_size, (erase_end - erase_start) / block_size);
}

static int32_t bbm_test_erase_unit_api(uint32_t addr)
{
    const flash_info_t *info = flash_drv_get_info();

    if (info == 0)
    {
        return FLASH_STATUS_EPERM;
    }
    return bbm_test_erase_api(addr, info->block_size);
}

static const flash_nand_bbm_debug_t *bbm_test_get_debug_api(void)
{
    memset(&g_bbm_test_debug, 0, sizeof(g_bbm_test_debug));
    flash_nand_bbm_get_debug(&g_bbm_test_debug);
    if ((g_bbm_test_debug.bbt_primary_block == 0u) &&
        (g_bbm_test_debug.bbt_mirror_block == 0u) &&
        (g_bbm_test_debug.bbt_sequence == 0u))
    {
        return 0;
    }
    return &g_bbm_test_debug;
}

#define flash_nand_bbm_init(id, base, bbm) bbm_test_init_api((id), (base), (bbm))
#define flash_nand_bbm_read(addr, data, len) bbm_test_read_api((addr), (data), (len))
#define flash_nand_bbm_write(addr, data, len) bbm_test_write_api((addr), (data), (len))
#define flash_nand_bbm_erase(addr, size) bbm_test_erase_api((addr), (size))
#define flash_nand_bbm_erase_unit(addr) bbm_test_erase_unit_api((addr))
#define flash_nand_bbm_get_debug() bbm_test_get_debug_api()
#define flash_nand_bbm_read_uuid(uuid, len) flash_drv_read_uuid((uuid), (len))
#define flash_nand_bbm_wp_set() flash_drv_wp_set()
#define flash_nand_bbm_wp_reset() flash_drv_wp_reset()

static void bbm_case_result(const char *case_id, const char *name, const char *status, const char *detail)
{
    rt_kprintf("BBM_CASE|%s|%s|%s|%s\n", case_id, name, status, detail ? detail : "");
}

static int bbm_expect_status(const char *case_id, const char *name, int32_t got, int32_t expect)
{
    char detail[48];

    if (got == expect)
    {
        rt_kprintf("BBM_CASE|%s|%s|PASS|status=%d\n", case_id, name, (int)got);
        return 1;
    }

    rt_snprintf(detail, sizeof(detail), "got=%d expect=%d", (int)got, (int)expect);
    bbm_case_result(case_id, name, "FAIL", detail);
    return 0;
}

static int32_t bbm_test_fresh_init(flash_base_param_t *base, flash_bbm_param_t *bbm)
{
    (void)flash_drv_mock_test_reset();
    return flash_nand_bbm_init(FLASH_ID_1, base, bbm);
}

static int bbm_test_init_ready(flash_base_param_t *base, flash_bbm_param_t *bbm)
{
    return bbm_test_fresh_init(base, bbm) == FLASH_STATUS_OK;
}

static void bbm_fill(uint8_t *data, uint32_t len, uint8_t seed)
{
    uint32_t index;

    for (index = 0u; index < len; ++index)
    {
        data[index] = (uint8_t)(seed + index);
    }
}

static int bbm_all_ff(const uint8_t *data, uint32_t len)
{
    uint32_t index;

    for (index = 0u; index < len; ++index)
    {
        if (data[index] != 0xFFu)
        {
            return 0;
        }
    }
    return 1;
}

static int bbm_init_layout_ok(const flash_base_param_t *base, const flash_bbm_param_t *bbm)
{
    return (base->type == FLASH_TYPE_NAND) &&
           (bbm->logical_block_count == 48u) &&
           (bbm->remap_pool_count >= 8u) &&
           (bbm->free_remap_count >= 8u) &&
           (bbm->factory_bad_count == 1u) &&
           (bbm->worn_bad_count == 0u) &&
           (bbm->logical_capacity == (48u * base->block_size));
}

int cmd_flash_bbm_full(int argc, char **argv)
{
    flash_base_param_t base;
    flash_bbm_param_t bbm;
    flash_info_t info;
    const flash_nand_bbm_debug_t *debug;
    uint32_t block_size;
    uint32_t logical_capacity;
    uint32_t pba;
    uint32_t pba_after;
    uint32_t sequence_a;
    uint32_t sequence_b;
    uint32_t sequence_c;
    uint32_t block;
    uint32_t index;
    int32_t status;
    int pass_count;
    int fail_count;
    int skip_count;

    (void)argc;
    (void)argv;
    pass_count = 0;
    fail_count = 0;
    skip_count = 0;
    rt_kprintf("BBM_FULL_BEGIN total=45\n");

#define BBM_PASS(id, name, detail) do { bbm_case_result((id), (name), "PASS", (detail)); ++pass_count; } while (0)
#define BBM_FAIL(id, name, detail) do { bbm_case_result((id), (name), "FAIL", (detail)); ++fail_count; } while (0)
#define BBM_SKIP(id, name, detail) do { bbm_case_result((id), (name), "SKIP", (detail)); ++skip_count; } while (0)
#define BBM_EXPECT(id, name, got, expect) do { if (bbm_expect_status((id), (name), (got), (expect))) { ++pass_count; } else { ++fail_count; } } while (0)

    status = bbm_test_fresh_init(&base, &bbm);
    if ((status == FLASH_STATUS_OK) && bbm_init_layout_ok(&base, &bbm))
    {
        BBM_PASS("INIT-01", "全新初始化", "layout_ok");
    }
    else
    {
        BBM_FAIL("INIT-01", "全新初始化", "layout_or_status_bad");
    }

    status = flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
    if ((status == FLASH_STATUS_OK) && bbm_init_layout_ok(&base, &bbm))
    {
        BBM_PASS("INIT-02", "重复初始化", "existing_bbt_loaded");
    }
    else
    {
        BBM_FAIL("INIT-02", "重复初始化", "reload_failed");
    }

    if (bbm_test_init_ready(&base, &bbm))
    {
        debug = flash_nand_bbm_get_debug();
        if (debug != 0)
        {
            (void)flash_nand_bbm_test_write_copy(debug->bbt_primary_block, 7u);
            (void)flash_nand_bbm_test_write_copy(debug->bbt_mirror_block, 8u);
            flash_nand_bbm_test_reset_state();
            status = flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
            debug = flash_nand_bbm_get_debug();
            if ((status == FLASH_STATUS_OK) && (debug != 0) && (debug->bbt_sequence == 8u))
            {
                BBM_PASS("INIT-03", "BBT双副本选最新", "sequence_8_loaded");
            }
            else
            {
                BBM_FAIL("INIT-03", "BBT双副本选最新", "load_latest_failed");
            }
        }
        else
        {
            BBM_FAIL("INIT-03", "BBT双副本选最新", "debug_null");
        }
    }
    else
    {
        BBM_FAIL("INIT-03", "BBT双副本选最新", "setup_failed");
    }

    if (bbm_test_init_ready(&base, &bbm))
    {
        debug = flash_nand_bbm_get_debug();
        if (debug != 0)
        {
            g_bbm_test_buf[0] = 0x00u;
            (void)flash_drv_mock_test_poke(debug->bbt_primary_block * base.block_size, g_bbm_test_buf, 1u);
            flash_nand_bbm_test_reset_state();
            status = flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
            BBM_EXPECT("INIT-04", "primary损坏从mirror恢复", status, FLASH_STATUS_OK);
        }
        else
        {
            BBM_FAIL("INIT-04", "primary损坏从mirror恢复", "debug_null");
        }
    }
    else
    {
        BBM_FAIL("INIT-04", "primary损坏从mirror恢复", "setup_failed");
    }

    status = flash_nand_bbm_init(FLASH_ID_1, 0, &bbm);
    BBM_EXPECT("INIT-05", "NULL base_out", status, FLASH_STATUS_EINVAL);
    status = flash_nand_bbm_init(FLASH_ID_1, &base, 0);
    BBM_EXPECT("INIT-06", "NULL bbm_out", status, FLASH_STATUS_EINVAL);

    (void)flash_drv_mock_test_override_geometry(FLASH_TYPE_NOR, 0u, 0u, 0u);
    status = flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
    BBM_EXPECT("INIT-07", "非NAND类型拒绝", status, FLASH_STATUS_ENOTSUP);

    (void)flash_drv_mock_test_override_geometry(FLASH_TYPE_NAND, 0u, 0u, CONFIG_FLASH_BBM_MAX_BLOCKS + 1u);
    status = flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
    BBM_EXPECT("INIT-08", "block_count越界", status, FLASH_STATUS_ENOMEM);

    (void)flash_drv_mock_test_override_geometry(FLASH_TYPE_NAND,
                                                CONFIG_FLASH_MAX_PAGE_SIZE * 2u,
                                                CONFIG_FLASH_MAX_PAGE_SIZE * 2u,
                                                0u);
    status = flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
    BBM_EXPECT("INIT-09", "page_size越界", status, FLASH_STATUS_ENOMEM);

    (void)flash_drv_mock_test_reset();
    (void)flash_drv_mock_init(&info);
    for (block = 48u; block < 64u; ++block)
    {
        (void)flash_drv_mock_mark_bad_block(block);
    }
    status = flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
    BBM_EXPECT("INIT-10", "剩余好块不足无法建表", status, FLASH_STATUS_EFULL);

    if (!bbm_test_init_ready(&base, &bbm))
    {
        BBM_FAIL("SETUP", "基础初始化", "cannot_continue");
        rt_kprintf("BBM_FULL_SUMMARY pass=%d fail=%d skip=%d total=45\n", pass_count, fail_count, skip_count);
        return -1;
    }
    block_size = base.block_size;
    logical_capacity = bbm.logical_capacity;

    memcpy(g_bbm_test_ref, "ABCD1234", 8u);
    status = flash_nand_bbm_write(0u, g_bbm_test_ref, 8u);
    memset(g_bbm_test_buf, 0, 8u);
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_read(0u, g_bbm_test_buf, 8u) == FLASH_STATUS_OK) &&
        (memcmp(g_bbm_test_buf, "ABCD1234", 8u) == 0))
    {
        BBM_PASS("READ-01", "单块内读", "memcmp_ok");
    }
    else
    {
        BBM_FAIL("READ-01", "单块内读", "read_or_memcmp_failed");
    }

    memcpy(g_bbm_test_ref, "CROSSRD", 8u);
    status = flash_nand_bbm_write(block_size - 4u, g_bbm_test_ref, 8u);
    memset(g_bbm_test_buf, 0, 8u);
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_read(block_size - 4u, g_bbm_test_buf, 8u) == FLASH_STATUS_OK) &&
        (memcmp(g_bbm_test_buf, g_bbm_test_ref, 8u) == 0))
    {
        BBM_PASS("READ-02", "跨块边界读", "memcmp_ok");
    }
    else
    {
        BBM_FAIL("READ-02", "跨块边界读", "read_or_memcmp_failed");
    }

    status = flash_nand_bbm_read(0u, g_bbm_test_buf, 2u * block_size);
    BBM_EXPECT("READ-03", "跨多块读", status, FLASH_STATUS_OK);
    g_bbm_test_buf[0] = 0x5Au;
    status = flash_nand_bbm_read(0u, g_bbm_test_buf, 0u);
    if ((status == FLASH_STATUS_OK) && (g_bbm_test_buf[0] == 0x5Au))
    {
        BBM_PASS("READ-04", "读零长度", "buffer_unchanged");
    }
    else
    {
        BBM_FAIL("READ-04", "读零长度", "bad_status_or_modified");
    }
    flash_nand_bbm_test_reset_state();
    status = flash_nand_bbm_read(0u, g_bbm_test_buf, 16u);
    BBM_EXPECT("READ-05", "未初始化时读", status, FLASH_STATUS_EPERM);
    (void)flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
    status = flash_nand_bbm_read(0u, 0, 16u);
    BBM_EXPECT("READ-06", "NULL读指针", status, FLASH_STATUS_EINVAL);
    status = flash_nand_bbm_read(logical_capacity + 100u, g_bbm_test_buf, 16u);
    BBM_EXPECT("READ-07", "读地址越界", status, FLASH_STATUS_EINVAL);
    status = flash_nand_bbm_read(logical_capacity - 8u, g_bbm_test_buf, 32u);
    BBM_EXPECT("READ-08", "读跨容量边界", status, FLASH_STATUS_EINVAL);

    if (bbm_test_init_ready(&base, &bbm))
    {
        memcpy(g_bbm_test_ref, "REMAP_TEST", 10u);
        (void)flash_nand_bbm_write(0u, g_bbm_test_ref, 10u);
        (void)flash_nand_bbm_get_physical_block(0u, &pba);
        (void)flash_drv_mock_mark_bad_block(pba);
        memcpy(g_bbm_test_ref, "REMAP_DONE", 10u);
        status = flash_nand_bbm_write(0u, g_bbm_test_ref, 10u);
        memset(g_bbm_test_buf, 0, 10u);
        (void)flash_nand_bbm_get_physical_block(0u, &pba_after);
        if ((status == FLASH_STATUS_OK) &&
            (flash_nand_bbm_read(0u, g_bbm_test_buf, 10u) == FLASH_STATUS_OK) &&
            (memcmp(g_bbm_test_buf, g_bbm_test_ref, 10u) == 0) &&
            (pba_after != pba))
        {
            BBM_PASS("READ-09", "从Remap后块读取", "remap_read_ok");
        }
        else
        {
            char detail[96];

            rt_snprintf(detail,
                        sizeof(detail),
                        "status=%d old=%lu new=%lu data=%02X%02X%02X%02X",
                        (int)status,
                        (unsigned long)pba,
                        (unsigned long)pba_after,
                        g_bbm_test_buf[0],
                        g_bbm_test_buf[1],
                        g_bbm_test_buf[2],
                        g_bbm_test_buf[3]);
            BBM_FAIL("READ-09", "从Remap后块读取", detail);
        }
    }

    status = flash_nand_bbm_read(0u, g_bbm_test_buf, block_size);
    BBM_EXPECT("READ-10", "精确块边界读", status, FLASH_STATUS_OK);

    (void)bbm_test_init_ready(&base, &bbm);
    bbm_fill(g_bbm_test_ref, 512u, 0x11u);
    status = flash_nand_bbm_write(0u, g_bbm_test_ref, 512u);
    memset(g_bbm_test_buf, 0, 512u);
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_read(0u, g_bbm_test_buf, 512u) == FLASH_STATUS_OK) &&
        (memcmp(g_bbm_test_buf, g_bbm_test_ref, 512u) == 0) &&
        (flash_nand_bbm_init(FLASH_ID_1, &base, &bbm) == FLASH_STATUS_OK) &&
        (bbm.free_remap_count == 8u))
    {
        BBM_PASS("WRITE-01", "单块内写", "memcmp_ok_no_remap");
    }
    else
    {
        BBM_FAIL("WRITE-01", "单块内写", "write_or_verify_failed");
    }

    bbm_fill(g_bbm_test_ref, 512u, 0x21u);
    status = flash_nand_bbm_write(block_size - 256u, g_bbm_test_ref, 512u);
    memset(g_bbm_test_buf, 0, 512u);
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_read(block_size - 256u, g_bbm_test_buf, 512u) == FLASH_STATUS_OK) &&
        (memcmp(g_bbm_test_buf, g_bbm_test_ref, 512u) == 0))
    {
        BBM_PASS("WRITE-02", "跨块边界写", "memcmp_ok");
    }
    else
    {
        BBM_FAIL("WRITE-02", "跨块边界写", "write_or_verify_failed");
    }

    bbm_fill(g_bbm_test_ref, 3u * block_size, 0x31u);
    status = flash_nand_bbm_write(0u, g_bbm_test_ref, 3u * block_size);
    memset(g_bbm_test_buf, 0, 3u * block_size);
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_read(0u, g_bbm_test_buf, 3u * block_size) == FLASH_STATUS_OK) &&
        (memcmp(g_bbm_test_buf, g_bbm_test_ref, 3u * block_size) == 0))
    {
        BBM_PASS("WRITE-03", "跨多块写", "memcmp_ok");
    }
    else
    {
        BBM_FAIL("WRITE-03", "跨多块写", "write_or_verify_failed");
    }
    status = flash_nand_bbm_write(0u, g_bbm_test_ref, 0u);
    BBM_EXPECT("WRITE-04", "写零长度", status, FLASH_STATUS_OK);
    flash_nand_bbm_test_reset_state();
    status = flash_nand_bbm_write(0u, g_bbm_test_ref, 16u);
    BBM_EXPECT("WRITE-05", "未初始化时写", status, FLASH_STATUS_EPERM);
    (void)flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
    status = flash_nand_bbm_write(0u, 0, 16u);
    BBM_EXPECT("WRITE-06", "NULL写指针", status, FLASH_STATUS_EINVAL);
    status = flash_nand_bbm_write(logical_capacity + 1u, g_bbm_test_ref, 16u);
    BBM_EXPECT("WRITE-07", "写地址越界", status, FLASH_STATUS_EINVAL);
    memset(g_bbm_test_ref, 0xA5, block_size);
    status = flash_nand_bbm_write(0u, g_bbm_test_ref, block_size);
    memset(g_bbm_test_buf, 0, block_size);
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_read(0u, g_bbm_test_buf, block_size) == FLASH_STATUS_OK) &&
        (memcmp(g_bbm_test_buf, g_bbm_test_ref, block_size) == 0))
    {
        BBM_PASS("WRITE-08", "整块写满", "all_a5");
    }
    else
    {
        BBM_FAIL("WRITE-08", "整块写满", "verify_failed");
    }

    (void)bbm_test_init_ready(&base, &bbm);
    memset(g_bbm_test_ref, 0x5A, block_size);
    (void)flash_nand_bbm_write(0u, g_bbm_test_ref, block_size);
    status = flash_nand_bbm_erase_unit(0u);
    memset(g_bbm_test_buf, 0, block_size);
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_read(0u, g_bbm_test_buf, block_size) == FLASH_STATUS_OK) &&
        bbm_all_ff(g_bbm_test_buf, block_size))
    {
        BBM_PASS("ERASE-01", "单块擦除", "all_ff");
    }
    else
    {
        BBM_FAIL("ERASE-01", "单块擦除", "verify_failed");
    }

    memset(g_bbm_test_ref, 0x3C, 3u * block_size);
    (void)flash_nand_bbm_write(0u, g_bbm_test_ref, 3u * block_size);
    status = flash_nand_bbm_erase(0u, 3u * block_size);
    memset(g_bbm_test_buf, 0, 3u * block_size);
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_read(0u, g_bbm_test_buf, 3u * block_size) == FLASH_STATUS_OK) &&
        bbm_all_ff(g_bbm_test_buf, 3u * block_size))
    {
        BBM_PASS("ERASE-02", "多块擦除", "all_ff");
    }
    else
    {
        BBM_FAIL("ERASE-02", "多块擦除", "verify_failed");
    }

    memset(g_bbm_test_ref, 0x66, 2u * block_size);
    (void)flash_nand_bbm_write(block_size, g_bbm_test_ref, block_size);
    status = flash_nand_bbm_erase(block_size + 100u, 256u);
    memset(g_bbm_test_buf, 0, block_size);
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_read(block_size, g_bbm_test_buf, block_size) == FLASH_STATUS_OK) &&
        bbm_all_ff(g_bbm_test_buf, block_size))
    {
        BBM_PASS("ERASE-03", "非对齐自动对齐", "lba1_all_ff");
    }
    else
    {
        BBM_FAIL("ERASE-03", "非对齐自动对齐", "verify_failed");
    }
    status = flash_nand_bbm_erase(0u, 0u);
    BBM_EXPECT("ERASE-04", "擦除零长度", status, FLASH_STATUS_OK);
    flash_nand_bbm_test_reset_state();
    status = flash_nand_bbm_erase(0u, 4096u);
    BBM_EXPECT("ERASE-05", "未初始化时擦除", status, FLASH_STATUS_EPERM);
    (void)flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
    status = flash_nand_bbm_erase(logical_capacity + block_size, block_size);
    BBM_EXPECT("ERASE-06", "擦除地址越界", status, FLASH_STATUS_EINVAL);
    status = flash_nand_bbm_erase(logical_capacity - 8u, 32u);
    BBM_EXPECT("ERASE-07", "擦除末尾跨边界", status, FLASH_STATUS_EINVAL);

    (void)bbm_test_init_ready(&base, &bbm);
    bbm_fill(g_bbm_test_ref, 32u, 0x80u);
    (void)flash_nand_bbm_write(0u, g_bbm_test_ref, 32u);
    (void)flash_nand_bbm_get_physical_block(0u, &pba);
    (void)flash_drv_mock_mark_bad_block(pba);
    status = flash_nand_bbm_write(0u, g_bbm_test_ref, 32u);
    (void)flash_nand_bbm_get_physical_block(0u, &pba_after);
    if ((status == FLASH_STATUS_OK) && (pba_after != pba))
    {
        BBM_PASS("REMAP-01", "单次Remap写入失败", "pba_changed");
    }
    else
    {
        BBM_FAIL("REMAP-01", "单次Remap写入失败", "remap_failed");
    }

    (void)bbm_test_init_ready(&base, &bbm);
    (void)flash_nand_bbm_get_physical_block(0u, &pba);
    (void)flash_drv_mock_mark_bad_block(pba);
    (void)flash_drv_mock_mark_bad_block(bbm.remap_pool_start);
    status = flash_nand_bbm_write(0u, g_bbm_test_ref, 32u);
    (void)flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
    if ((status == FLASH_STATUS_OK) && (bbm.worn_bad_count >= 2u))
    {
        BBM_PASS("REMAP-02", "替换块也失败后再次Remap", "worn_bad_ge_2");
    }
    else
    {
        BBM_FAIL("REMAP-02", "替换块也失败后再次Remap", "status_or_count_bad");
    }

    (void)bbm_test_init_ready(&base, &bbm);
    status = FLASH_STATUS_OK;
    for (index = 0u; index < bbm.remap_pool_count; ++index)
    {
        (void)flash_nand_bbm_get_physical_block(index, &pba);
        (void)flash_drv_mock_mark_bad_block(pba);
        memset(g_bbm_test_ref, (int)(0x90u + index), 32u);
        status = flash_nand_bbm_write(index * block_size, g_bbm_test_ref, 32u);
        if (status != FLASH_STATUS_OK)
        {
            break;
        }
    }
    if (status == FLASH_STATUS_OK)
    {
        (void)flash_nand_bbm_get_physical_block(index, &pba);
        (void)flash_drv_mock_mark_bad_block(pba);
        memset(g_bbm_test_ref, 0xE3, 32u);
        status = flash_nand_bbm_write(index * block_size, g_bbm_test_ref, 32u);
    }
    BBM_EXPECT("REMAP-03", "替换池耗尽", status, FLASH_STATUS_EFULL);

    (void)bbm_test_init_ready(&base, &bbm);
    (void)flash_nand_bbm_get_physical_block(0u, &pba);
    (void)flash_drv_mock_mark_bad_block(pba);
    status = flash_nand_bbm_erase_unit(0u);
    (void)flash_nand_bbm_get_physical_block(0u, &pba_after);
    if ((status == FLASH_STATUS_OK) && (pba_after != pba))
    {
        BBM_PASS("REMAP-04", "擦除触发Remap", "pba_changed");
    }
    else
    {
        BBM_FAIL("REMAP-04", "擦除触发Remap", "remap_failed");
    }

    memcpy(g_bbm_test_ref, "PERSIST_REMAP", 13u);
    (void)flash_nand_bbm_write(0u, g_bbm_test_ref, 13u);
    flash_nand_bbm_test_reset_state();
    status = flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
    memset(g_bbm_test_buf, 0, 13u);
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_read(0u, g_bbm_test_buf, 13u) == FLASH_STATUS_OK) &&
        (memcmp(g_bbm_test_buf, g_bbm_test_ref, 13u) == 0))
    {
        BBM_PASS("REMAP-05", "Remap后BBT持久化", "read_after_reinit_ok");
    }
    else
    {
        BBM_FAIL("REMAP-05", "Remap后BBT持久化", "verify_failed");
    }

    debug = flash_nand_bbm_get_debug();
    if (debug != 0)
    {
        BBM_PASS("PERSIST-01", "primary+mirror双写", "debug_valid");
    }
    else
    {
        BBM_FAIL("PERSIST-01", "primary+mirror双写", "debug_null");
    }
    (void)bbm_test_init_ready(&base, &bbm);
    debug = flash_nand_bbm_get_debug();
    if (debug != 0)
    {
        uint32_t old_primary;
        uint32_t old_mirror;

        old_primary = debug->bbt_primary_block;
        old_mirror = debug->bbt_mirror_block;
        (void)flash_drv_mock_mark_bad_block(old_primary);
        status = flash_nand_bbm_test_force_persist();
        debug = flash_nand_bbm_get_debug();
        if ((status == FLASH_STATUS_OK) &&
            (debug != 0) &&
            (debug->bbt_primary_block != old_primary) &&
            (debug->bbt_primary_block != old_mirror))
        {
            BBM_PASS("PERSIST-02", "primary写失败重定位", "primary_relocated");
        }
        else
        {
            BBM_FAIL("PERSIST-02", "primary写失败重定位", "relocalize_failed");
        }

        old_primary = debug ? debug->bbt_primary_block : 0u;
        old_mirror = debug ? debug->bbt_mirror_block : 0u;
        (void)flash_drv_mock_mark_bad_block(old_mirror);
        status = flash_nand_bbm_test_force_persist();
        debug = flash_nand_bbm_get_debug();
        if ((status == FLASH_STATUS_OK) &&
            (debug != 0) &&
            (debug->bbt_mirror_block != old_mirror) &&
            (debug->bbt_mirror_block != debug->bbt_primary_block))
        {
            BBM_PASS("PERSIST-03", "mirror写失败重定位", "mirror_relocated");
        }
        else
        {
            BBM_FAIL("PERSIST-03", "mirror写失败重定位", "relocalize_failed");
        }
    }
    else
    {
        BBM_FAIL("PERSIST-02", "primary写失败重定位", "debug_null");
        BBM_FAIL("PERSIST-03", "mirror写失败重定位", "debug_null");
    }

    debug = flash_nand_bbm_get_debug();
    sequence_a = debug ? debug->bbt_sequence : 0u;
    (void)flash_nand_bbm_test_force_persist();
    debug = flash_nand_bbm_get_debug();
    sequence_b = debug ? debug->bbt_sequence : 0u;
    (void)flash_nand_bbm_test_force_persist();
    debug = flash_nand_bbm_get_debug();
    sequence_c = debug ? debug->bbt_sequence : 0u;
    if ((sequence_a < sequence_b) && (sequence_b < sequence_c))
    {
        BBM_PASS("PERSIST-04", "sequence单调递增", "monotonic");
    }
    else
    {
        BBM_FAIL("PERSIST-04", "sequence单调递增", "not_monotonic");
    }

    memset(g_bbm_test_buf, 0, 16u);
    status = flash_nand_bbm_read_uuid(g_bbm_test_buf, 16u);
    for (index = 0u; index < 16u; ++index)
    {
        g_bbm_test_ref[index] = (uint8_t)(0xA0u + index);
    }
    if ((status == FLASH_STATUS_OK) && (memcmp(g_bbm_test_buf, g_bbm_test_ref, 16u) == 0))
    {
        BBM_PASS("PASS-01", "UUID读取透传", "uuid_ok");
    }
    else
    {
        BBM_FAIL("PASS-01", "UUID读取透传", "uuid_bad");
    }
    status = flash_nand_bbm_wp_set();
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_write(0u, g_bbm_test_ref, 16u) != FLASH_STATUS_OK))
    {
        BBM_PASS("PASS-02", "写保护设置", "write_rejected");
    }
    else
    {
        BBM_FAIL("PASS-02", "写保护设置", "write_not_rejected");
    }
    status = flash_nand_bbm_wp_reset();
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_write(0u, g_bbm_test_ref, 16u) == FLASH_STATUS_OK))
    {
        BBM_PASS("PASS-03", "写保护解除", "write_ok");
    }
    else
    {
        BBM_FAIL("PASS-03", "写保护解除", "write_failed");
    }
    debug = flash_nand_bbm_get_debug();
    if ((debug != 0) && (debug->bbt_primary_block < base.block_count) && (debug->bbt_mirror_block < base.block_count))
    {
        BBM_PASS("PASS-04", "Debug信息获取", "debug_valid");
    }
    else
    {
        BBM_FAIL("PASS-04", "Debug信息获取", "debug_invalid");
    }
    flash_nand_bbm_test_reset_state();
    debug = flash_nand_bbm_get_debug();
    if (debug == 0)
    {
        BBM_PASS("PASS-05", "未初始化Debug信息", "null_ok");
    }
    else
    {
        BBM_FAIL("PASS-05", "未初始化Debug信息", "not_null");
    }
    (void)flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);

    memcpy(g_bbm_test_ref, "EDGE_ZERO_TEST!!", 16u);
    status = flash_nand_bbm_write(0u, g_bbm_test_ref, 16u);
    memset(g_bbm_test_buf, 0, 16u);
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_read(0u, g_bbm_test_buf, 16u) == FLASH_STATUS_OK) &&
        (memcmp(g_bbm_test_buf, g_bbm_test_ref, 16u) == 0) &&
        (flash_nand_bbm_erase_unit(0u) == FLASH_STATUS_OK))
    {
        BBM_PASS("EDGE-01", "地址0读写擦", "ok");
    }
    else
    {
        BBM_FAIL("EDGE-01", "地址0读写擦", "failed");
    }

    memcpy(g_bbm_test_ref, "LAST_BLOCK_TEST!", 16u);
    status = flash_nand_bbm_write(logical_capacity - 16u, g_bbm_test_ref, 16u);
    memset(g_bbm_test_buf, 0, 16u);
    if ((status == FLASH_STATUS_OK) &&
        (flash_nand_bbm_read(logical_capacity - 16u, g_bbm_test_buf, 16u) == FLASH_STATUS_OK) &&
        (memcmp(g_bbm_test_buf, g_bbm_test_ref, 16u) == 0))
    {
        BBM_PASS("EDGE-02", "末地址读写", "memcmp_ok");
    }
    else
    {
        BBM_FAIL("EDGE-02", "末地址读写", "verify_failed");
    }

    status = FLASH_STATUS_OK;
    for (index = 0u; index < 10u; ++index)
    {
        uint32_t round_addr = (index % 4u) * block_size;
        memset(g_bbm_test_ref, (int)(0x40u + index), block_size);
        if ((flash_nand_bbm_write(round_addr, g_bbm_test_ref, block_size) != FLASH_STATUS_OK) ||
            (flash_nand_bbm_read(round_addr, g_bbm_test_buf, block_size) != FLASH_STATUS_OK) ||
            (memcmp(g_bbm_test_buf, g_bbm_test_ref, block_size) != 0))
        {
            status = FLASH_STATUS_EIO;
            break;
        }
    }
    BBM_EXPECT("EDGE-03", "多轮写读一致性", status, FLASH_STATUS_OK);

    status = FLASH_STATUS_OK;
    for (block = 0u; block < 48u; ++block)
    {
        memset(g_bbm_test_ref, (int)(block + 1u), block_size);
        if ((flash_nand_bbm_write(block * block_size, g_bbm_test_ref, block_size) != FLASH_STATUS_OK) ||
            (flash_nand_bbm_read(block * block_size, g_bbm_test_buf, block_size) != FLASH_STATUS_OK) ||
            (memcmp(g_bbm_test_buf, g_bbm_test_ref, block_size) != 0))
        {
            status = FLASH_STATUS_EIO;
            break;
        }
    }
    BBM_EXPECT("EDGE-04", "全部逻辑块写满读回", status, FLASH_STATUS_OK);

    (void)flash_drv_mock_test_reset();
    (void)flash_drv_mock_init(&info);
    (void)flash_drv_mock_test_clear_bad_blocks();
    (void)flash_drv_mock_mark_bad_block(3u);
    status = flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
    (void)flash_nand_bbm_get_physical_block(3u, &pba);
    if ((status == FLASH_STATUS_OK) && (pba >= bbm.remap_pool_start))
    {
        BBM_PASS("EDGE-05", "工厂坏块在LBA范围映射", "mapped_to_pool");
    }
    else
    {
        BBM_FAIL("EDGE-05", "工厂坏块在LBA范围映射", "mapping_bad");
    }

    debug = flash_nand_bbm_get_debug();
    if (debug != 0)
    {
        uint32_t corrupt_addr = (debug->bbt_primary_block * base.block_size) + sizeof(flash_shell_bbt_header_t);
        g_bbm_test_buf[0] = 0xAAu;
        (void)flash_drv_mock_test_poke(corrupt_addr, g_bbm_test_buf, 1u);
        flash_nand_bbm_test_reset_state();
        status = flash_nand_bbm_init(FLASH_ID_1, &base, &bbm);
        BBM_EXPECT("EDGE-06", "BBT CRC拒绝篡改", status, FLASH_STATUS_OK);
    }
    else
    {
        BBM_FAIL("EDGE-06", "BBT CRC拒绝篡改", "debug_null");
    }

    rt_kprintf("BBM_FULL_SUMMARY pass=%d fail=%d skip=%d total=45\n", pass_count, fail_count, skip_count);
    rt_kprintf("BBM_FULL_END\n");
    return (fail_count == 0) ? 0 : -1;

#undef BBM_PASS
#undef BBM_FAIL
#undef BBM_SKIP
#undef BBM_EXPECT
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_bbm_full, __cmd_flash_bbm_full, run full NAND BBM test matrix);
#undef flash_nand_bbm_init
#undef flash_nand_bbm_read
#undef flash_nand_bbm_write
#undef flash_nand_bbm_erase
#undef flash_nand_bbm_erase_unit
#undef flash_nand_bbm_get_debug
#undef flash_nand_bbm_read_uuid
#undef flash_nand_bbm_wp_set
#undef flash_nand_bbm_wp_reset
#endif
#endif

/**
 * @brief Shell command: write one byte to ZB35Q01 NAND OOB area.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector: flash_oob_write <block> <page> <offset> <byte>.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_oob_write(int argc, char **argv)
{
    return cmd_nand_oob_write(argc, argv);
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_oob_write, __cmd_flash_oob_write, write one byte to ZB35Q01 NAND OOB area);

/**
 * @brief Shell command: read one byte from ZB35Q01 NAND OOB area (read-only).
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector: flash_oob_read <block> <page> <offset>.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_oob_read(int argc, char **argv)
{
    return cmd_nand_oob_read(argc, argv);
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_oob_read, __cmd_flash_oob_read, read one byte from ZB35Q01 NAND OOB area);

/**
 * @brief Shell command: write one byte to WB25N01GV NAND OOB area.
 *
 * Usage: wb_oob_write <block> <page> <offset> <byte>
 *   block:  physical block index (0-based, 0~1023)
 *   page:   page within block (0~63)
 *   offset: byte offset within OOB area (0~63)
 *   byte:   value to write (0x00~0xFF)
 *
 * Routes through flash_drv_write_oob which dispatches to qspi_wb_nand_oob_write.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_wb_oob_write(int argc, char **argv)
{
    return cmd_nand_oob_write(argc, argv);
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_wb_oob_write, __cmd_wb_oob_write, write one byte to WB25N01GV NAND OOB area);

/**
 * @brief Shell command: read bytes from WB25N01GV NAND OOB area.
 *
 * Usage: wb_oob_read <pba> [page] [offset] [len]
 *   pba:    physical block index (0-based)
 *   page:   page within block (default 0)
 *   offset: byte offset within OOB (default 0)
 *   len:    bytes to read (default 8, max 64)
 *
 * Routes through flash_drv_read_oob which dispatches to qspi_wb_nand_oob_read.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_wb_oob_read(int argc, char **argv)
{
    return cmd_nand_oob_read(argc, argv);
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_wb_oob_read, __cmd_wb_oob_read, read bytes from WB25N01GV NAND OOB area);

/**
 * @brief Shell command: write one byte to GD5F1GQ5 NAND OOB area.
 *
 * Usage: gd_oob_write <block> <page> <offset> <byte>
 *   block:  physical block index (0-based, 0~1023)
 *   page:   page within block (0~63)
 *   offset: byte offset within OOB area (0~127)
 *   byte:   value to write (0x00~0xFF)
 *
 * Routes through flash_drv_write_oob which dispatches to qspi_gd_nand_oob_write.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_gd_oob_write(int argc, char **argv)
{
    return cmd_nand_oob_write(argc, argv);
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_gd_oob_write, __cmd_gd_oob_write, write one byte to GD5F1GQ5 NAND OOB area);





/**
 * @brief Shell command: read bytes from GD5F1GQ5 NAND OOB area.
 *
 * Usage: gd_oob_read <pba> [page] [offset] [len]
 *   pba:    physical block index (0-based)
 *   page:   page within block (default 0)
 *   offset: byte offset within OOB (default 0)
 *   len:    bytes to read (default 8, max 128)
 *
 * Routes through flash_drv_read_oob which dispatches to qspi_gd_nand_oob_read.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_gd_oob_read(int argc, char **argv)
{
    return cmd_nand_oob_read(argc, argv);
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_gd_oob_read, __cmd_gd_oob_read, read bytes from GD5F1GQ5 NAND OOB area);

/**
 * @brief Shell command: erase one physical block on WB25N01GV NAND Flash.
 *
 * Usage: wb_block_erase <block>
 *   block: physical block index (0-based, 0~1023)
 *
 * Directly calls qspi_wb_nand_block_erase (D8h Block Erase).
 * This is a destructive operation — all pages in the block become 0xFF.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_wb_block_erase(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t block;
    enum FlashState state;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }
    if (argc < 2)
    {
        rt_kprintf("Usage: wb_block_erase <block>\n");
        return -1;
    }

    block = (uint32_t)strtoul(argv[1], NULL, 0);
    if (block >= params->base.block_count)
    {
        rt_kprintf("Block %lu out of range (max %lu)\n",
                   (unsigned long)block,
                   (unsigned long)(params->base.block_count - 1u));
        return -1;
    }

    state = qspi_wb_nand_block_erase((uint16_t)block);
    rt_kprintf("wb_block_erase pba=%lu state=%d\n",
               (unsigned long)block, (int)state);
    return (state == FlashOK) ? 0 : -1;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_wb_block_erase, __cmd_wb_block_erase, erase one block on WB25N01GV NAND);

/**
 * @brief Shell command: erase one physical block on GD5F1GQ5 NAND Flash.
 *
 * Usage: gd_block_erase <block>
 *   block: physical block index (0-based, 0~1023)
 *
 * Directly calls qspi_gd_nand_block_erase (D8h Block Erase).
 * This is a destructive operation — all pages in the block become 0xFF.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on failure.
 */
int cmd_gd_block_erase(int argc, char **argv)
{
    const flash_context_t *params;
    uint32_t block;
    enum FlashState state;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND))
    {
        rt_kprintf("NAND not initialized. Run flash_init first.\n");
        return -1;
    }
    if (argc < 2)
    {
        rt_kprintf("Usage: gd_block_erase <block>\n");
        return -1;
    }

    block = (uint32_t)strtoul(argv[1], NULL, 0);
    if (block >= params->base.block_count)
    {
        rt_kprintf("Block %lu out of range (max %lu)\n",
                   (unsigned long)block,
                   (unsigned long)(params->base.block_count - 1u));
        return -1;
    }

    state = qspi_gd_nand_block_erase((uint16_t)block);
    rt_kprintf("gd_block_erase pba=%lu state=%d\n",
               (unsigned long)block, (int)state);
    return (state == FlashOK) ? 0 : -1;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_gd_block_erase, __cmd_gd_block_erase, erase one block on GD5F1GQ5 NAND);

/**
 * @brief Print UUID bytes as a hex string to the RT-Thread console.
 *
 * @param[in] uuid UUID byte array.
 * @param[in] len  Number of bytes to print.
 *
 * @return None.
 */
static void print_uuid(const uint8_t *uuid, uint32_t len)
{
    uint32_t i;
    for (i = 0u; i < len; ++i)
    {
        rt_kprintf("%02X", uuid[i]);
    }
    rt_kprintf("\n");
}

/**
 * @brief Dump a memory buffer in hex with an address prefix.
 *
 * Output format is 16 bytes per line: `ADDR: XX XX ...`.
 *
 * @param[in] data Buffer to dump.
 * @param[in] addr Base address printed for the first byte (display only).
 * @param[in] len  Number of bytes to dump.
 *
 * @return None.
 */
static void hexdump(const uint8_t *data, uint32_t addr, uint32_t len)
{
    uint32_t i;
    for (i = 0u; i < len; i += 16u)
    {
        uint32_t j;
        rt_kprintf("%08X: ", (unsigned int)(addr + i));
        for (j = 0u; j < 16u && (i + j) < len; ++j)
        {
            rt_kprintf("%02X ", data[i + j]);
        }
        rt_kprintf("\n");
    }
}

#if CONFIG_FLASH_ENABLE_BBM
/**
 * @brief Print BBM BBT copy information from a given NAND block.
 *
 * This helper reads the first page of the specified block, interprets the
 * header, and optionally dumps additional bytes for debugging.
 *
 * @param[in] name     Label printed in console output.
 * @param[in] block    Physical block index that may contain a BBT copy.
 * @param[in] dump_len Number of payload bytes to dump after the header.
 *
 * @return None.
 */
static void print_bbt_copy(const char *name, uint32_t block, uint32_t dump_len)
{
    const flash_context_t *params;
    const flash_base_param_t *base;
    flash_shell_bbt_header_t header;
    uint32_t first_page;
    uint32_t raw_addr;
    int32_t status;

    params = flash_get_params();
    if ((params == 0) || (params->base.type != FLASH_TYPE_NAND) || (params->base.page_size == 0u))
    {
        rt_kprintf("%s: NAND is not ready\n", name);
        return;
    }

    base = &params->base;
    if (block >= base->block_count)
    {
        rt_kprintf("%s: invalid block=%lu\n", name, (unsigned long)block);
        return;
    }

    first_page = block * base->pages_per_block;
    raw_addr = block * base->block_size;
    status = flash_nand_bbm_debug_read_block_first_page(block, NandFlashBuffer, base->page_size);
    if (status != FLASH_STATUS_OK)
    {
        rt_kprintf("%s: block=%lu read failed: %d\n",
                   name, (unsigned long)block, (int)status);
        return;
    }

    memcpy(&header, NandFlashBuffer, sizeof(header));
    rt_kprintf("%s: block=%lu raw=0x%08lX page=%lu\n",
               name,
               (unsigned long)block,
               (unsigned long)raw_addr,
               (unsigned long)first_page);
    rt_kprintf("  magic=0x%08lX version=%u remap_items=%u\n",
               (unsigned long)header.magic,
               (unsigned int)header.version,
               (unsigned int)header.remap_items);
    rt_kprintf("  total_blocks=%lu sequence=%lu\n",
               (unsigned long)header.total_blocks,
               (unsigned long)header.sequence);
    rt_kprintf("  pool_start=%lu pool_size=%u pool_consumed=%u\n",
               (unsigned long)header.pool_start,
               (unsigned int)header.pool_size,
               (unsigned int)header.pool_consumed);

    if (dump_len > base->page_size)
    {
        dump_len = base->page_size;
    }
    if (dump_len > 0u)
    {
        hexdump(NandFlashBuffer, raw_addr, dump_len);
    }
}
#endif
#endif/*CONFIG_FLASH_ENABLE_SHELL*/
