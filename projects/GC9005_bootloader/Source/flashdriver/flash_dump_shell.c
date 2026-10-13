//#include <rtthread.h>
//#include <finsh.h>
#include <string.h>
#include <stdlib.h>

#include "flash_cfg.h"
#include "flash_drv.h"
#if CONFIG_FLASH_ENABLE_SHELL
#ifdef CONFIG_FLASH_9005_CFG
#if CONFIG_FLASH_ENABLE_CHIP_SELECT && !CONFIG_FLASH_ENABLE_MOCK_BACKEND
#include "gc9005_flash.h"
#endif
#endif

#include "flash_if.h"
#include "ff.h"
#include "diskio.h"
#ifdef CONFIG_FLASH_9005_CFG
#include "gc9005_sdio.h"
#endif

#include "drv_usbh.h"

extern int checkMSDDevice(void);
extern uint8_t CFG_Get_sd_slot_channel(void);
#define SYN_GET_SD_SLOT_CHANNEL (CFG_Get_sd_slot_channel())

/* Shared RAM buffer base and size (from upgrade_ci.h) */
#define DUMP_BUFFER_ADDRESS  ((uint8_t *)0x20180000)
#define DUMP_BUFFER_SIZE     (0x10000u)   /* 64 KB — within USB MSC SCSI limits */

/* Flash XIP base — addresses >= this are normalized to logical offset */
#define FLASH_XIP_BASE       0xA0000000u

/* Progress report granularity: print every N% */
#define PROGRESS_STEP_PCT    10u

static const char *g_apcDrivePath[3] = { "0:", "1:", "2:" };

/* Tells the fixture SM to skip FS unmount/remount during an active dump */
volatile bool g_bFlashDumpActive = false;

/**
 * @brief Probe for a FATFS volume: prefer already-mounted, fall back to
 *        hardware detection + mount.  Never unmounts — the volume stays
 *        available for other subsystems (e.g. the fixture SM).
 *
 * The volume numbers match diskio.c: DEV_MMC=1 (SD), DEV_USB=2 (USB).
 *
 * @param pcDrive Out: pointer into g_apcDrivePath for the active drive.
 * @return FR_OK on success, or a FATFS error code.
 */
static FRESULT probe_drive(const char **pcDrive)
{
    FILINFO fno;
    struct usbh_msc *pt;
    static FATFS s_stFatFs;

    /* USB MSD — try already-mounted first */
    if (f_stat("2:/", &fno) == FR_OK)
    {
        *pcDrive = g_apcDrivePath[2];
        return FR_OK;
    }

    /* USB MSD — hardware present but not yet mounted */
    if (checkMSDDevice() == 1)
    {
        pt = msc_dev_probe(500);
        if ((pt != NULL) && (f_mount(&s_stFatFs, "2:", 1) == FR_OK))
        {
            *pcDrive = g_apcDrivePath[2];
            return FR_OK;
        }
    }

    /* SD card — try already-mounted first */
    if (f_stat("1:/", &fno) == FR_OK)
    {
        *pcDrive = g_apcDrivePath[1];
        return FR_OK;
    }

    /* SD card — hardware present but not yet mounted */
    if (SDCardSDIO_CheckInsert(SYN_GET_SD_SLOT_CHANNEL))
    {
        if (f_mount(&s_stFatFs, "1:", 1) == FR_OK)
        {
            *pcDrive = g_apcDrivePath[1];
            return FR_OK;
        }
    }

    return FR_DISK_ERR;
}

/**
 * @brief Build a non-conflicting file path by appending "_N" before the extension.
 *
 * Checks `base` first; if it exists, tries `name_1.ext`, `name_2.ext`, ... up
 * to 999. The output buffer must hold at least (strlen(base) + 6) bytes.
 *
 * @param pcOut  Output buffer receiving the safe path.
 * @param outLen Size of pcOut in bytes.
 * @param pcBase Desired base filename (e.g. "dump.bin").
 * @param pcDrive FATFS drive prefix ("1:" or "2:").
 */
static void resolve_safe_path(char *pcOut, size_t outLen,
                              const char *pcBase, const char *pcDrive)
{
    FILINFO fno;
    FRESULT fr;
    char full[128];
    const char *pcDot;
    size_t baseLen;
    int seq;

    /* Build full path: "N:filename" */
    snprintf(full, sizeof(full), "%s%s", pcDrive, pcBase);

    fr = f_stat(full, &fno);
    if (fr != FR_OK)
    {
        strncpy(pcOut, full, outLen);
        return;
    }

    /* Find extension dot */
    pcDot = strrchr(pcBase, '.');
    baseLen = pcDot ? (size_t)(pcDot - pcBase) : strlen(pcBase);

    for (seq = 1; seq < 1000; seq++)
    {
        if (pcDot != NULL)
            snprintf(full, sizeof(full), "%s%.*s_%d%s",
                     pcDrive, (int)baseLen, pcBase, seq, pcDot);
        else
            snprintf(full, sizeof(full), "%s%s_%d",
                     pcDrive, pcBase, seq);

        fr = f_stat(full, &fno);
        if (fr != FR_OK)
        {
            strncpy(pcOut, full, outLen);
            return;
        }
    }

    /* Fallback — should not happen */
    strncpy(pcOut, full, outLen);
}

/**
 * @brief Shell command: read flash and write to USB drive or SD card.
 *
 * Usage: flash_dump <filename> [addr] [len]
 *
 * - If addr/len are omitted the entire logical Flash1 capacity is dumped.
 * - Addresses >= 0xA0000000 are normalized to logical offsets.
 * - The command auto-selects Flash1 if it is not already the active chip.
 * - Storage priority: USB MSD, then SD card.
 * - If the target file exists "_1", "_2", ... is appended.
 *
 * @param argc Shell argument count.
 * @param argv Shell argument vector.
 * @return 0 on success, -1 on shell-level failure.
 */
int cmd_flash_dump(int argc, char **argv)
{
    const flash_context_t *pCtx;
    uint32_t ulAddr, ulLen, ulTotal, ulDone;
    uint32_t ulPct, ulNextPct;
    const char *pcDrive;
    FRESULT fr;
    FIL stFile;
    UINT uWritten;
    char acPath[128];
    uint8_t *pBuf;
    int32_t lStatus;

    /* ---------- 0. Ensure Flash1 is ready ---------- */
    pCtx = flash_get_params();
    if ((pCtx == NULL) || (pCtx->base.id != FLASH_ID_1))
    {
#if CONFIG_FLASH_ENABLE_CHIP_SELECT && !CONFIG_FLASH_ENABLE_MOCK_BACKEND
        select_flash((FlashSelection)FLASH_ID_1);
#endif
        lStatus = flash_init(FLASH_ID_1);
        if (lStatus != FLASH_STATUS_OK)
        {
            rt_kprintf("Flash1 init failed: %d\n", (int)lStatus);
            return -1;
        }
        pCtx = flash_get_params();
    }

    if ((pCtx == NULL) || (pCtx->ifx.logical_capacity == 0u))
    {
        rt_kprintf("Flash1 not detected or has zero capacity\n");
        return -1;
    }

    /* ---------- 1. Parse arguments ---------- */
    if (argc < 2)
    {
        rt_kprintf("Usage: flash_dump <filename> [addr] [len]\n");
        rt_kprintf("  filename : output file name (e.g. dump.bin)\n");
        rt_kprintf("  addr     : start address (default: 0)\n");
        rt_kprintf("  len      : byte count (default: full Flash1 capacity)\n");
        rt_kprintf("  Addresses >= 0x%08lX are normalized to logical offsets.\n",
                   (unsigned long)FLASH_XIP_BASE);
        return -1;
    }

    ulAddr = (argc >= 3) ? (uint32_t)strtoul(argv[2], NULL, 0) : 0u;
    ulLen  = (argc >= 4) ? (uint32_t)strtoul(argv[3], NULL, 0) : pCtx->ifx.logical_capacity;

    /* Normalize XIP address */
    if (ulAddr >= FLASH_XIP_BASE)
        ulAddr -= FLASH_XIP_BASE;

    /* Default length = full capacity */
    if ((argc < 4) || (ulLen == 0u))
        ulLen = pCtx->ifx.logical_capacity;

    /* Range check */
    if ((ulAddr + ulLen) > pCtx->ifx.logical_capacity)
    {
        rt_kprintf("Range [0x%08lX, 0x%08lX) exceeds Flash1 capacity 0x%08lX\n",
                   (unsigned long)ulAddr,
                   (unsigned long)(ulAddr + ulLen),
                   (unsigned long)pCtx->ifx.logical_capacity);
        return -1;
    }

    if (ulLen == 0u)
    {
        rt_kprintf("Nothing to dump (len=0)\n");
        return -1;
    }

    /* ---------- 2. Probe for an already-mounted FATFS volume ---------- */
    fr = probe_drive(&pcDrive);
    if (fr != FR_OK)
    {
        rt_kprintf("No USB drive or SD card found (neither 2:/ nor 1:/ is mounted)\n");
        return -1;
    }

    /* Tell the fixture SM to skip FS unmount/remount during the dump */
    g_bFlashDumpActive = true;

    /* ---------- 3. Resolve safe output path ---------- */
    resolve_safe_path(acPath, sizeof(acPath), argv[1], pcDrive);

    /* ---------- 4. Create / overwrite file ---------- */
    fr = f_open(&stFile, acPath, FA_WRITE | FA_CREATE_ALWAYS);
    if (fr != FR_OK)
    {
        rt_kprintf("Cannot create file %s (fr=%d)\n", acPath, (int)fr);
        g_bFlashDumpActive = false;
        return -1;
    }

    rt_kprintf("Dumping Flash1 [0x%08lX..0x%08lX) %lu bytes -> %s\n",
               (unsigned long)ulAddr,
               (unsigned long)(ulAddr + ulLen),
               (unsigned long)ulLen,
               acPath);

    /* ---------- 5. Read & write in chunks ---------- */
    pBuf   = DUMP_BUFFER_ADDRESS;
    ulTotal = ulLen;
    ulDone  = 0u;
    ulNextPct = PROGRESS_STEP_PCT;

    while (ulDone < ulTotal)
    {
        uint32_t ulChunk = ulTotal - ulDone;
        if (ulChunk > DUMP_BUFFER_SIZE)
            ulChunk = DUMP_BUFFER_SIZE;

        lStatus = flash_read(ulAddr + ulDone, pBuf, ulChunk);
        if (lStatus != FLASH_STATUS_OK)
        {
            rt_kprintf("\nFlash read error at 0x%08lX: %d\n",
                       (unsigned long)(ulAddr + ulDone), (int)lStatus);
            f_close(&stFile);
            g_bFlashDumpActive = false;
            return -1;
        }

        fr = f_write(&stFile, pBuf, (UINT)ulChunk, &uWritten);
        if ((fr != FR_OK) || (uWritten != ulChunk))
        {
            rt_kprintf("\nFile write error at offset 0x%08lX (fr=%d, wrote=%u/%lu)\n",
                       (unsigned long)ulDone, (int)fr,
                       (unsigned int)uWritten, (unsigned long)ulChunk);
            f_close(&stFile);
            g_bFlashDumpActive = false;
            return -1;
        }

        ulDone += ulChunk;

        /* Progress output */
        ulPct = (ulDone * 100u) / ulTotal;
        if (ulPct >= ulNextPct)
        {
            rt_kprintf("  %lu%% (%lu / %lu bytes)\n",
                       (unsigned long)ulPct,
                       (unsigned long)ulDone,
                       (unsigned long)ulTotal);
            ulNextPct = ((ulPct / PROGRESS_STEP_PCT) + 1u) * PROGRESS_STEP_PCT;
        }
    }

    /* ---------- 6. Close (keep volume mounted for other system users) ---------- */
    f_close(&stFile);
    g_bFlashDumpActive = false;

    /* ---------- 7. Done ---------- */
    rt_kprintf("Dump complete: %lu bytes written to %s\n",
               (unsigned long)ulDone, acPath);
    return 0;
}
FINSH_FUNCTION_EXPORT_ALIAS(cmd_flash_dump, __cmd_flash_dump,
                            dump flash data to USB drive or SD card);
#endif/*CONFIG_FLASH_ENABLE_SHELL*/
