/*
 * Copyright (C) 2018-2020 AICSemi Ltd.
 *
 * All Rights Reserved
 */

#ifndef _SDIO_PORT_H_
#define _SDIO_PORT_H_

#include "aic_config.h"
#include "../../drv/macif/rwnx_defs.h"
#include "../../common/api/co_list.h"
#include <stdio.h>


#define SDIO_RX_BUF_COUNT   32
#define SDIO_RX_BUF_SIZE    2048

struct aic_sdio_reg {
    u8 bytemode_len_reg;
    u8 intr_config_reg;
    u8 sleep_reg;
    u8 wakeup_reg;
    u8 flow_ctrl_reg;
    u8 flowctrl_mask_reg;
    u8 register_block;
    u8 bytemode_enable_reg;
    u8 block_cnt_reg;
    u8 misc_int_status_reg;
    u8 rd_fifo_addr;
    u8 wr_fifo_addr;
};

struct aic_sdio_dev {
    u8 *aggr_buf;
    u8 *aggr_buf_align;
    u8 *head;
    u8 *tail;
    u32 aggr_count;
    u32 len;
    int32 fw_avail_bufcnt;
    u32 aggr_end;
    rtos_mutex bus_txrx;
    u32 tx_pktcnt;
    struct aic_sdio_reg sdio_reg;
};

struct sdio_buf_node_s {
    struct co_list_hdr hdr;
    uint8_t *buf_raw; // static alloced
    uint8_t *buf; // 64B aligned, rx in-use
    uint16_t buf_len;
    uint16_t pad_len;
};

struct sdio_buf_list_s {
    struct co_list list;
    rtos_mutex mutex;
    rtos_semaphore sdio_rx_node_sema;
};

//rt-thread
#if PLATFORM_SUPPORT_RTTHREAD
#include "drivers/sdio.h"
#include "drivers/mmcsd_card.h"
#include "drivers/mmcsd_core.h"

typedef struct rt_sdio_function   sdio_func_t;
typedef struct rt_sdio_device_id  sdio_device_id;
typedef rt_sdio_irq_handler_t sdio_irq_handler_t;

typedef void (*aic_sdio_irq_cb)(sdio_func_t *);

int sys_wifi_report_data(void *buff, int len);
void sdio_f0_writeb(sdio_func_t *func, unsigned char b, unsigned int addr, int *err_ret);

unsigned char sys_sdio_readb(sdio_func_t *func, unsigned long addr, int *err);
void sys_sdio_writeb(sdio_func_t *func, unsigned char b, unsigned long addr, int *err);
long sys_sdio_memcpy_fromio(sdio_func_t *func, unsigned char *dest, unsigned long addr, int count);
long sys_sdio_memcpy_toio(sdio_func_t *func, unsigned long addr, unsigned char *src, int count);
void sys_sdio_claim_host(sdio_func_t *func);
void sys_sdio_release_host(sdio_func_t *func);                
long sys_sdio_claim_irq(sdio_func_t *func, sdio_irq_handler_t irqhdl);
long sys_sdio_release_irq(sdio_func_t *func);

#define sdio_claim_host         sys_sdio_claim_host
//#define sdio_release_host(m)  rt_kprintf("%s: %d\n",__func__, __LINE__);sys_sdio_release_host(m);
#define sdio_release_host    sys_sdio_release_host
#define sdio_readb              sys_sdio_readb
#define sdio_writeb             sys_sdio_writeb
#define sdio_memcpy_fromio      sys_sdio_memcpy_fromio
#define sdio_memcpy_toio        sys_sdio_memcpy_toio
#define sdio_claim_irq          sys_sdio_claim_irq
#define sdio_release_irq        sys_sdio_release_irq
#endif


uint8_t crc8_ponl_107(uint8_t *p_buffer, uint16_t cal_size);
extern bool sdio_readb_cmd52(uint32_t addr, uint8_t *data);
bool sdio_readb_cmd52_func2(uint32_t addr, uint8_t *data);
extern bool sdio_writeb_cmd52(uint32_t addr, uint8_t data);
bool sdio_writeb_cmd52_func2(uint32_t addr, uint8_t data);
extern bool sdio_write_cmd53(uint32_t dataPort,uint8_t *dat, size_t size);
extern bool sdio_read_cmd53(uint32_t dataPort,uint8_t *dat, size_t size);
extern bool _sdio_read_reg(uint32_t addr, uint32_t *data);
extern bool aic_sdio_set_block_size(unsigned int blksize);
extern uint32_t sdio_get_block_size(void);
extern bool sdio_host_init(struct rwnx_hw *rwnx_hw, void (*sdio_isr)(void));
extern bool sdio_host_deinit(struct rwnx_hw *rwnx_hw);
extern bool sdio_host_enable_isr(bool enable);
extern bool is_truly_isr(void);
bool sdio_set_bwidth(uint8_t bwidth);
bool sdio_set_clk(uint32_t clk);
int aicwf_sdio_tx_msg(u8 *buf, uint32_t count, u8 *out);
int aicwf_sdio_send_check();
int aicwf_sdio_send(u8 *pkt_data, uint32_t pkt_len, bool last);
struct sdio_buf_node_s *sdio_buf_alloc(uint16_t buf_len);
void sdio_buf_free(struct sdio_buf_node_s *node);
void sdio_release_func2(void);
#endif /* _SDIO_H_ */

