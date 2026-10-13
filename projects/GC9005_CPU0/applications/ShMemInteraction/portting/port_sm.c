/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2024-07-08     huyt       the first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include "drv_common.h"
#include <port_sm.h>
#ifdef MIRACAST_SM_BUFF_TYPE_HEAP_ALLOC
#include <mheap_alloc.h>
#endif

#define DBG_TAG     "SM"
#define DBG_LVL     DBG_INFO
#include <rtdbg.h>

#include "gc90x_shmemmanage.h"
#include "gc90x_shmemtransport.h"


#define DATA_EVT_FIFO_NOT_FULL      0x1

enum h264_status_type{
    H264_STATUS_INIT = 0x00,
    H264_STATUS_PLAYING = 0x01,
    H264_STATUS_STOPPING = 0x02,
    H264_STATUS_STOPPED = 0x03,
};

struct data_ctrl{
    struct{
        void *addr;
        uint32_t size;
        uint32_t flag;
    }data[MIRACAST_DATA_QUE_COUNT];
    uint8_t index_w;
    uint8_t index_r;
    uint16_t count;
    enum h264_status_type status;
    rt_event_t evt;
    rt_sem_t sem;
    rt_mutex_t mutex;
}data_handle;

#define CMD_TOMEOUT_TICKS       rt_tick_from_millisecond(3000)
#if 0
static const unsigned int crc32tab[] = {
    0x00000000L, 0x77073096L, 0xee0e612cL, 0x990951baL,
    0x076dc419L, 0x706af48fL, 0xe963a535L, 0x9e6495a3L,
    0x0edb8832L, 0x79dcb8a4L, 0xe0d5e91eL, 0x97d2d988L,
    0x09b64c2bL, 0x7eb17cbdL, 0xe7b82d07L, 0x90bf1d91L,
    0x1db71064L, 0x6ab020f2L, 0xf3b97148L, 0x84be41deL,
    0x1adad47dL, 0x6ddde4ebL, 0xf4d4b551L, 0x83d385c7L,
    0x136c9856L, 0x646ba8c0L, 0xfd62f97aL, 0x8a65c9ecL,
    0x14015c4fL, 0x63066cd9L, 0xfa0f3d63L, 0x8d080df5L,
    0x3b6e20c8L, 0x4c69105eL, 0xd56041e4L, 0xa2677172L,
    0x3c03e4d1L, 0x4b04d447L, 0xd20d85fdL, 0xa50ab56bL,
    0x35b5a8faL, 0x42b2986cL, 0xdbbbc9d6L, 0xacbcf940L,
    0x32d86ce3L, 0x45df5c75L, 0xdcd60dcfL, 0xabd13d59L,
    0x26d930acL, 0x51de003aL, 0xc8d75180L, 0xbfd06116L,
    0x21b4f4b5L, 0x56b3c423L, 0xcfba9599L, 0xb8bda50fL,
    0x2802b89eL, 0x5f058808L, 0xc60cd9b2L, 0xb10be924L,
    0x2f6f7c87L, 0x58684c11L, 0xc1611dabL, 0xb6662d3dL,
    0x76dc4190L, 0x01db7106L, 0x98d220bcL, 0xefd5102aL,
    0x71b18589L, 0x06b6b51fL, 0x9fbfe4a5L, 0xe8b8d433L,
    0x7807c9a2L, 0x0f00f934L, 0x9609a88eL, 0xe10e9818L,
    0x7f6a0dbbL, 0x086d3d2dL, 0x91646c97L, 0xe6635c01L,
    0x6b6b51f4L, 0x1c6c6162L, 0x856530d8L, 0xf262004eL,
    0x6c0695edL, 0x1b01a57bL, 0x8208f4c1L, 0xf50fc457L,
    0x65b0d9c6L, 0x12b7e950L, 0x8bbeb8eaL, 0xfcb9887cL,
    0x62dd1ddfL, 0x15da2d49L, 0x8cd37cf3L, 0xfbd44c65L,
    0x4db26158L, 0x3ab551ceL, 0xa3bc0074L, 0xd4bb30e2L,
    0x4adfa541L, 0x3dd895d7L, 0xa4d1c46dL, 0xd3d6f4fbL,
    0x4369e96aL, 0x346ed9fcL, 0xad678846L, 0xda60b8d0L,
    0x44042d73L, 0x33031de5L, 0xaa0a4c5fL, 0xdd0d7cc9L,
    0x5005713cL, 0x270241aaL, 0xbe0b1010L, 0xc90c2086L,
    0x5768b525L, 0x206f85b3L, 0xb966d409L, 0xce61e49fL,
    0x5edef90eL, 0x29d9c998L, 0xb0d09822L, 0xc7d7a8b4L,
    0x59b33d17L, 0x2eb40d81L, 0xb7bd5c3bL, 0xc0ba6cadL,
    0xedb88320L, 0x9abfb3b6L, 0x03b6e20cL, 0x74b1d29aL,
    0xead54739L, 0x9dd277afL, 0x04db2615L, 0x73dc1683L,
    0xe3630b12L, 0x94643b84L, 0x0d6d6a3eL, 0x7a6a5aa8L,
    0xe40ecf0bL, 0x9309ff9dL, 0x0a00ae27L, 0x7d079eb1L,
    0xf00f9344L, 0x8708a3d2L, 0x1e01f268L, 0x6906c2feL,
    0xf762575dL, 0x806567cbL, 0x196c3671L, 0x6e6b06e7L,
    0xfed41b76L, 0x89d32be0L, 0x10da7a5aL, 0x67dd4accL,
    0xf9b9df6fL, 0x8ebeeff9L, 0x17b7be43L, 0x60b08ed5L,
    0xd6d6a3e8L, 0xa1d1937eL, 0x38d8c2c4L, 0x4fdff252L,
    0xd1bb67f1L, 0xa6bc5767L, 0x3fb506ddL, 0x48b2364bL,
    0xd80d2bdaL, 0xaf0a1b4cL, 0x36034af6L, 0x41047a60L,
    0xdf60efc3L, 0xa867df55L, 0x316e8eefL, 0x4669be79L,
    0xcb61b38cL, 0xbc66831aL, 0x256fd2a0L, 0x5268e236L,
    0xcc0c7795L, 0xbb0b4703L, 0x220216b9L, 0x5505262fL,
    0xc5ba3bbeL, 0xb2bd0b28L, 0x2bb45a92L, 0x5cb36a04L,
    0xc2d7ffa7L, 0xb5d0cf31L, 0x2cd99e8bL, 0x5bdeae1dL,
    0x9b64c2b0L, 0xec63f226L, 0x756aa39cL, 0x026d930aL,
    0x9c0906a9L, 0xeb0e363fL, 0x72076785L, 0x05005713L,
    0x95bf4a82L, 0xe2b87a14L, 0x7bb12baeL, 0x0cb61b38L,
    0x92d28e9bL, 0xe5d5be0dL, 0x7cdcefb7L, 0x0bdbdf21L,
    0x86d3d2d4L, 0xf1d4e242L, 0x68ddb3f8L, 0x1fda836eL,
    0x81be16cdL, 0xf6b9265bL, 0x6fb077e1L, 0x18b74777L,
    0x88085ae6L, 0xff0f6a70L, 0x66063bcaL, 0x11010b5cL,
    0x8f659effL, 0xf862ae69L, 0x616bffd3L, 0x166ccf45L,
    0xa00ae278L, 0xd70dd2eeL, 0x4e048354L, 0x3903b3c2L,
    0xa7672661L, 0xd06016f7L, 0x4969474dL, 0x3e6e77dbL,
    0xaed16a4aL, 0xd9d65adcL, 0x40df0b66L, 0x37d83bf0L,
    0xa9bcae53L, 0xdebb9ec5L, 0x47b2cf7fL, 0x30b5ffe9L,
    0xbdbdf21cL, 0xcabac28aL, 0x53b39330L, 0x24b4a3a6L,
    0xbad03605L, 0xcdd70693L, 0x54de5729L, 0x23d967bfL,
    0xb3667a2eL, 0xc4614ab8L, 0x5d681b02L, 0x2a6f2b94L,
    0xb40bbe37L, 0xc30c8ea1L, 0x5a05df1bL, 0x2d02ef8dL
};
unsigned int CRC_u32Crc32(unsigned int crc, unsigned char *buffer, unsigned int size)
{
    unsigned int i;
    unsigned int tmp_crc = crc;

    for (i = 0; i < size; i++)
    {
        tmp_crc = crc32tab[(tmp_crc ^ buffer[i]) & 0xff] ^ (tmp_crc >> 8);
    }

    return tmp_crc;
}
#endif

static int sm_send(uint8_t *buff, uint32_t size, uint8_t *data, uint32_t dataLen, uint32_t flag)
{
    int32_t ret = 0;
    rt_mq_t mq = HAL_SharedRAM_Get_MQPtr(MQ_INDEX);
    uint32_t id = ReadUint32_BigEndian(&buff[0]);

    rt_tick_t tick0 = rt_tick_get();
    rt_mutex_take(data_handle.mutex, RT_WAITING_FOREVER);
    ret = HAL_SharedRAM_Send_NormalMsg(MQ_INDEX, buff, size);
    if(ret < 0)
    {
        LOG_E("send sm fail");
        goto return_handle;
    }

    LOG_D("send success");

    rt_err_t err = (rt_err_t)rt_mq_recv(mq, data, dataLen, CMD_TOMEOUT_TICKS);
#if RT_VER_NUM >= 0x50001
    if ((rt_ssize_t)err == dataLen)
    {
        err = RT_EOK;
    }
#endif
    if (RT_EOK != err)
    {
        LOG_E("\nsm_send:cmd=%08X timeout\n", ReadUint32_BigEndian(buff));
        ret = err;
        goto return_handle;
    }

    uint32_t id_ret = ReadUint32_BigEndian(&data[0]);
    LOG_D("recv resp id:%X", id);

    if(id != id_ret)
    {
        LOG_E("\nline:%d, not support id [0x%08X-0x%08X]\n", __LINE__, id, id_ret);
        ret = -1;
        goto return_handle;
    }
    uint8_t *ptr = (uint8_t *)ReadUint32_BigEndian(&data[4]);
    if(id_ret == SM_CMD_PUSH_H264)
    {
        if(flag & SM_ADDR_MALLOC_FLAG) {
            rt_free_align(ptr);
        }
#ifdef MIRACAST_SM_BUFF_TYPE_HEAP_ALLOC
        else if (flag & SM_ADDR_HEAP_ALLOC_FLAG){
            mheap_free(ptr);
        }
#endif
    } else if(id_ret == SM_CMD_SET_QR_STR) {
        if(flag & SM_ADDR_MALLOC_FLAG) {
            rt_free_align(ptr);
        }
    }
return_handle:
    rt_mutex_release(data_handle.mutex);
    rt_tick_t tick1 = rt_tick_get();
    if((tick1 - tick0) > 500) {
        LOG_W("sm timout [%d-%d]", tick0, tick1);
        ret = -2;
    }

    return ret;
}

static void sm_h264dec_send_pool_handle(void *addr, uint32_t size, uint32_t flag)
{
    uint8_t buf[12] = {0};
    uint8_t resp[8] = {0};

    if(addr == NULL || size == 0) {
        LOG_E("size err");
        return;
    }
    WriteUint32_BigEndian(&buf[0], SM_CMD_PUSH_H264);
    WriteUint32_BigEndian(&buf[4], (uint32_t)addr);
    WriteUint32_BigEndian(&buf[8], size);
    ccm_FlushInvalidateDCache_by_Addr(addr, size);

    sm_send(buf, sizeof(buf), resp, sizeof(resp), flag);
}

void port_sm_h264dec_start(void)
{
    data_handle.status = H264_STATUS_PLAYING;
#ifdef MIRACAST_FRAME_RATE
    port_sm_h264dec_setframerate(MIRACAST_FRAME_RATE);
#endif
}
void port_sm_h264dec_stop(void)
{
    uint32_t recved;
    uint8_t buf[12] = {0};
    uint8_t resp[8] = {0};
    data_handle.status = H264_STATUS_STOPPING;
    WriteUint32_BigEndian(&buf[0], SM_CMD_H264_STOP);

    while(data_handle.count > 0) {
        rt_event_recv(data_handle.evt, DATA_EVT_FIFO_NOT_FULL, RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, rt_tick_from_millisecond(100), &recved);
    }
    sm_send(buf, sizeof(buf), resp, sizeof(resp), SM_ADDR_NO_CARE);
    data_handle.status = H264_STATUS_STOPPED;
    LOG_I("stop screen cast");
}

void port_sm_h264dec_wait_fifo_not_full(void)
{
    uint32_t recved;
    if(data_handle.count >= MIRACAST_DATA_QUE_COUNT) {
        rt_event_recv(data_handle.evt, DATA_EVT_FIFO_NOT_FULL, RT_EVENT_FLAG_OR | RT_EVENT_FLAG_CLEAR, RT_WAITING_FOREVER, &recved);
    }
}

void port_sm_h264dec_send_pool(void *addr, uint32_t size, uint32_t flag)
{
    if(addr == NULL || size == 0) {
        LOG_E("size err");
        return;
    }
    if(data_handle.status == H264_STATUS_PLAYING) {
        data_handle.data[data_handle.index_w].addr = addr;
        data_handle.data[data_handle.index_w].size = size;
        data_handle.data[data_handle.index_w].flag = flag;
        data_handle.index_w++;
        data_handle.index_w %= MIRACAST_DATA_QUE_COUNT;
        data_handle.count++;

        rt_event_control(data_handle.evt, RT_IPC_CMD_RESET, 0);
        rt_sem_release(data_handle.sem);
    }
}

void port_sm_h264dec_setframerate(uint32_t rate)
{
    uint8_t buf[12] = {0};
    uint8_t resp[8] = {0};
    WriteUint32_BigEndian(&buf[0], SM_CMD_SET_RATE);
    WriteUint32_BigEndian(&buf[4], rate);
    sm_send(buf, sizeof(buf), resp, sizeof(resp), SM_ADDR_NO_CARE);
    LOG_I("set frame rate");
}

unsigned int crc32_le(unsigned char *data, unsigned int length, unsigned int crc_i)
{
    unsigned char i;
    unsigned int crc = crc_i;        // Initial value : 0xffffffff
    while(length--)
    {
        crc ^= *data++;                // crc ^= *data; data++;
        for (i = 0; i < 8; ++i)
        {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xEDB88320;// 0xEDB88320= reverse 0x04C11DB7
            else
                crc = (crc >> 1);
        }
    }
    return ~crc;
}

//return >0: fw valid addr  0: fw invalid  <0: other err
int port_sm_load_wlan_fw(void **pfw)
{
    uint8_t buf[12] = {0};
    uint8_t resp[8] = {0};

    if(pfw == NULL) {
        return 0;
    }
    WriteUint32_BigEndian(&buf[0], SM_CMD_GET_DRV_BIN);
    WriteUint32_BigEndian(&buf[4], 0x6D);  //'m'  the fisrt character of malloc
    int ret = sm_send(buf, sizeof(buf), resp, sizeof(resp), SM_ADDR_NO_CARE);
    if(ret < 0)
    {
        LOG_E("sm_send err %d\n", ret);
        return ret;
    }

    uint32_t addr = ReadUint32_BigEndian(&resp[4]);  //len + wlanfw + crc
    int wlanFWLen  = *(int *)addr;         //wlanFWLen = valid wlanfw len + crc len
//    LOG_I("resp %08X %d ", addr, wlanFWLen);

    if(wlanFWLen < 0) {
        LOG_E("len err %d\n", wlanFWLen);
        return -1;
    }
    uint32_t crcStoreValue = ReadUint32_LittleEndian((uint8_t *)(addr + 4 + wlanFWLen -4));
    uint32_t crcCalculateValue = crc32_le((unsigned char *)(addr+4), wlanFWLen-4, 0xFFFFFFFF);

    LOG_I("crc %08X %08X", crcStoreValue, crcCalculateValue);

    ccm_InvalidateDCache_by_Addr((void *)addr, wlanFWLen+4);
    ret = (crcStoreValue == crcCalculateValue) ? wlanFWLen - 4 : 0;
    *pfw = (void *)(addr+4);
    return ret;
}

void port_sm_release_wlan_fw(void **pfw)
{
    uint8_t buf[12] = {0};
    uint8_t resp[8] = {0};
    uint32_t addr = (uint32_t)*pfw;

    LOG_I("release fw");
    WriteUint32_BigEndian(&buf[0], SM_CMD_GET_DRV_BIN);
    WriteUint32_BigEndian(&buf[4], 0x72);  //'r'  the fisrt character of release
    WriteUint32_BigEndian(&buf[8], addr-4);
    sm_send(buf, sizeof(buf), resp, sizeof(resp), SM_ADDR_NO_CARE);
}

void port_sm_set_qr_code(char *qr_string, uint32_t flag)
{
    uint8_t buf[12] = {0};
    uint8_t resp[8] = {0};

    WriteUint32_BigEndian(&buf[0], SM_CMD_SET_QR_STR);
    WriteUint32_BigEndian(&buf[4], (uint32_t)qr_string);
    WriteUint32_BigEndian(&buf[8], rt_strlen(qr_string));
    ccm_FlushInvalidateDCache_by_Addr(qr_string, rt_strlen(qr_string));
    sm_send(buf, sizeof(buf), resp, sizeof(resp), flag);
}

static void thread_handle_entry(void* parameter)
{
    while(1) {
        rt_sem_take(data_handle.sem, RT_WAITING_FOREVER);
        sm_h264dec_send_pool_handle(data_handle.data[data_handle.index_r].addr,
                                    data_handle.data[data_handle.index_r].size,
                                    data_handle.data[data_handle.index_r].flag);
        data_handle.index_r++;
        data_handle.index_r %= MIRACAST_DATA_QUE_COUNT;
        data_handle.count --;
        rt_event_send(data_handle.evt, DATA_EVT_FIFO_NOT_FULL);
        //rt_thread_delay(1);
    }
}

#define THREAD_PRIORITY    16
#define THREAD_STACK_SIZE  1024
#define THREAD_TIMESLICE   5
int ShareMemoryTaskInit(void)
{
    rt_thread_t tid = RT_NULL;
    rt_memset(&data_handle, 0, sizeof(data_handle));
    data_handle.status = H264_STATUS_INIT;

    data_handle.mutex = rt_mutex_create("muxdata", RT_IPC_FLAG_FIFO);
    if(data_handle.mutex == RT_NULL) {
        LOG_E("mutex create fail");
    }

    data_handle.sem = rt_sem_create("semdata", 0, RT_IPC_FLAG_FIFO);
    if(data_handle.sem == RT_NULL) {
        LOG_E("sem create fail");
    }

    data_handle.evt = rt_event_create("evtdata", RT_IPC_FLAG_FIFO);
    if(data_handle.evt == RT_NULL) {
        LOG_E("evt create fail");
    }

    rt_event_send(data_handle.evt, DATA_EVT_FIFO_NOT_FULL);

    tid = rt_thread_create("thdata", thread_handle_entry, NULL, THREAD_STACK_SIZE, THREAD_PRIORITY, THREAD_TIMESLICE);
    if(tid)
    {
        rt_thread_startup(tid);
        LOG_I("port h264 task create success");
    } else
    {
        LOG_E("tid create fail");
        // 清理已创建的内核对象
         rt_mutex_delete(data_handle.mutex);
         rt_sem_delete(data_handle.sem);
         rt_event_delete(data_handle.evt);
         return -RT_ERROR;

    }

    return 0;
}
INIT_COMPONENT_EXPORT(ShareMemoryTaskInit);


int ShareMemoryHandshake(void)
{
    rt_mq_t mq = HAL_SharedRAM_Get_MQPtr(MQ_INDEX);
    if(mq == NULL)
    {
        LOG_E("mq is null");
        return -1;
    }
    return 0;
}


