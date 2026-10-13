/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2022-09-20     mazy         the first version
 */
#include <rtthread.h>
#include <rtdevice.h>
#include "drv_common.h"
#include "drv_usbh.h"

#include <dfs_fs.h>
#include <dfs_posix.h>

#include "h264decode.h"
#include "platform.h"
#include "ffmpeg_promp4.h"

#define DBG_TAG     "T.usbh"
#define DBG_LVL     DBG_LOG
#include <rtdbg.h>


volatile uint32_t gMountFSSuccessFlag = 0;
extern u16 WorkingPageID;;

int CheckSD_Insert(void);
int CheckUSB_Insert(void);
static void usb_main(void* parameter)
{
    uint32_t h264StreamSource = *(uint32_t *)parameter;
    uint32_t gSDDebounceCnt = 0 ;

    if(h264StreamSource == H264STREAM_FROM_UDISK)
    {
        rt_thread_mdelay(50);

        //尝试挂载文件系统
        if (dfs_mount(USB_HOST_DEVICE, "/", "elm", 0, 0) == 0)
        {
            gMountFSSuccessFlag = 1;
            H264_DecodeInit(WorkingPageID);
            LOG_I("Filesystem mount success!");
        }

        while(1)
        {
            rt_thread_mdelay(50);

            if(0 == gMountFSSuccessFlag)  //从无到有，是U盘插入操作
            {
                if(0 == CheckUSB_Insert())
                {
                    continue;
                }

                //检测到U盘插入
                if (dfs_mount(USB_HOST_DEVICE, "/", "elm", 0, 0) == 0)
                {
                    gMountFSSuccessFlag = 1;
                    H264_DecodeInit(WorkingPageID);
                    LOG_I("Filesystem mount success!");
                }
            }
            else
            {
                if(1 == CheckUSB_Insert())
                {
                    continue;
                }

                //检测到U盘拔出
                gMountFSSuccessFlag = 0;
                H264_DecodeDeinit();
                FFMPEG_CodecDeinit(WorkingPageID);
                dfs_unmount("/");
                LOG_I("Filesystem unmount success!");
            }
        }
    }
    else if(h264StreamSource == H264STREAM_FROM_TF_CARD)
    {
        rt_thread_mdelay(50);

        //尝试挂载文件系统
        if (dfs_mount("sdioex", "/", "elm", 0, 0) == 0)
        {
            gMountFSSuccessFlag = 1;
            H264_DecodeInit(WorkingPageID);
            LOG_I("Filesystem mount success!");
        }

        while(1)
        {
            rt_thread_mdelay(50);

            if(0 == gMountFSSuccessFlag)  //从无到有，是TF卡插入操作
            {
                if(0 == CheckSD_Insert())
                {
                    continue;
                }

                //检测到TF卡插入
                if (dfs_mount("sdioex", "/", "elm", 0, 0) == 0)
                {
                    gMountFSSuccessFlag = 1;
                    H264_DecodeInit(WorkingPageID);
                    LOG_I("Filesystem mount success!");
                }
            }
            else
            {
                if(1 == CheckSD_Insert())
                {
                    gSDDebounceCnt = 0;      // 恢复插入状态，清零计数
                    continue;
                }

                if(++gSDDebounceCnt < 10)    // 连续 10 次 × 50ms = 500ms 才确认拔出
                {
                    continue;
                    LOG_I("no tf\n");
                }

                gSDDebounceCnt = 0;
                //检测到TF卡拔出
                gMountFSSuccessFlag = 0;
                H264_DecodeDeinit();
                FFMPEG_CodecDeinit(WorkingPageID);
                dfs_unmount("/");
                LOG_I("tf Filesystem unmount success!");
            }
        }
    }
    else
    {

    }

    while(1)
    {
        rt_thread_mdelay(500);
    }
}

void MountFS_Thread(uint32_t h264StreamSource)
//static void mount_usb(int argc, char**argv)
{
#ifndef USE_FFMPEG_LIB
    return ;
#endif

    static uint8_t  flag = 0;
    static uint32_t sH264StreamSource = 0;

    if(flag > 0) return ;

    sH264StreamSource = h264StreamSource;

    rt_thread_t tid = RT_NULL;
    tid = rt_thread_create("usb_main", usb_main, &sH264StreamSource, 15*1024, 15, 5);
    if (tid != RT_NULL) {
        rt_thread_startup(tid);
    } else {
        rt_kprintf("failed to create mount usb thread.\n");
    }

    flag = 1;
}
//MSH_CMD_EXPORT(mount_usb, mount the usb to filesystem);

