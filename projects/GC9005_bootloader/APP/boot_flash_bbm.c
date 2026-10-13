/**
 * @file boot_flash_bbm.c
 * @brief - NAND BBM (Bad Block Management) 函数
 *
 * =============================================================================
 */

/* 构建系统生成的配置头: NAND 配置使能时定义 FLASH_DRIVER_SUB
 * (main.c 通过 usb_config.h 间接包含, 此处直接包含以保持一致)。 */
#include "gc_heap_config.h"

#if defined FLASH_DRIVER_SUB
#include "flash_if.h"
#include "flash_drv.h"
#include "flash_boot_log.h"
#include "flash_adapt.h"
#include "upgrade_ce.h"
#include <rtthread.h>
#include <stdio.h>

static void boot_flash_delay_ms(uint32_t ms)
{
    rt_thread_mdelay(ms);
}

static void boot_flash_vlog(const char *fmt, va_list args)
{
    char log_buf[256];

    (void)vsnprintf(log_buf, sizeof(log_buf), fmt, args);
    log_buf[sizeof(log_buf) - 1u] = '\0';
    UPG_LOG("%s", log_buf);
}

static void boot_flash_register_adapt(void)
{
    static const flash_adapt_ops_t ops =
    {
        boot_flash_delay_ms,
        boot_flash_vlog
    };

    flash_adapt_register(&ops);
}

void make_bad_block(uint32_t bad)
{
#if 1
    /* Make one NAND physical block bad: write 0x00 to OOB byte0 of page0. */
        uint8_t oob_marker;

        oob_marker = 0xFFu;
        flash_drv_read_oob(bad, 0u, 0u, &oob_marker, 1u);
        UPG_LOG("make bad before pba=%lu marker=0x%02x\r\n",
                       (unsigned long)bad, (unsigned int)oob_marker);

       flash_drv_write_oob(bad, 0u, 0u, 0x00u);
       UPG_LOG("make bad write pba=%lu \r\n",
                       (unsigned long)bad);

        oob_marker = 0xFFu;
        flash_drv_read_oob(bad, 0u, 0u, &oob_marker, 1u);
        UPG_LOG("make bad after pba=%lu marker=0x%02x is_bad=%d\r\n",
                       (unsigned long)bad,
                       (unsigned int)oob_marker,
                       (int)flash_drv_is_bad_block(bad));
#endif

}

void make_good_block(uint32_t good)
{
#if 1
    /* Restore one NAND physical block: if the OOB marker shows the block is
     * already good, do nothing; otherwise erase the block so OOB returns to
     * 0xFF. NOTE: erasing also erases all data in that physical block.
     */

        uint8_t oob_marker;
        int     is_bad;
        const flash_info_t *flash_info;

        flash_info = flash_drv_get_info();
        if ((flash_info != 0) && (flash_info->type == FLASH_TYPE_NAND))
        {
            oob_marker = 0x00u;
            flash_drv_read_oob(good, 0u, 0u, &oob_marker, 1u);
            UPG_LOG("restore bad before pba=%lu marker=0x%02x\r\n",
                           (unsigned long)good, (unsigned int)oob_marker);

            is_bad = flash_drv_is_bad_block(good);
            if (is_bad == 0)
            {
                UPG_LOG("restore bad skip pba=%lu already good",
                           (unsigned long)good);
                return;
            }
            if (is_bad < 0)
            {
                UPG_LOG("restore bad skip pba=%lu marker read error=%d\r\n",
                           (unsigned long)good, is_bad);
                return;
            }

            flash_drv_erase_unit(good * flash_info->block_size);
            UPG_LOG("restore bad erase pba=%lu \r\n",
                           (unsigned long)good);

            oob_marker = 0x00u;
            flash_drv_read_oob(good, 0u, 0u, &oob_marker, 1u);
            UPG_LOG("restore bad after pba=%lu marker=0x%02x is_bad=%d\r\n",
                           (unsigned long)good,
                           (unsigned int)oob_marker,
                           (int)flash_drv_is_bad_block(good));
        }

#endif
}

/**
 * @brief BBM 总入口 ( entry) - main() 调用的唯一接口。
 *
 * @details 原 main() 中 FLASH_DRIVER_SUB 分支的初始化与测试流程整体移至此处：
 *          1. 注册 flash 适配层 (延时/日志回调);
 *          2. flash_init(0) 初始化;
 *          3. 坏块制造/恢复测试 (按需取消注释, 如 make_bad_block/make_good_block);
 *          4. 同步 BBM 重映射表到 DRAM cache 硬件 LUT。
 */
void flash_bbm_boot_init(void)
{
    //hw_board_init_io();
    boot_flash_register_adapt();
    flash_init(0);
     //make_good_block(260);
     // make_good_block(81);

     //flash_init(0);
     //make_good_block(69);
     //flash_init(0);
     flash_if_sync_dram_cache_lut();
}
#endif
