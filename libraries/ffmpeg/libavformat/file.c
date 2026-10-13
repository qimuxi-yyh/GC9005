/*
 * buffered file I/O
 * Copyright (c) 2001 Fabrice Bellard
 *
 * This file is part of FFmpeg.
 *
 * FFmpeg is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * FFmpeg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with FFmpeg; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

#include "libavutil/avstring.h"
#include "libavutil/internal.h"
#include "libavutil/opt.h"
#include "avformat.h"
#if HAVE_DIRENT_H
//#include <dirent.h>
#endif
//#include <fcntl.h>
#if HAVE_IO_H
#include <io.h>
#endif
#if HAVE_UNISTD_H
#include <unistd.h>
#endif
//#include <sys/stat.h>
#include <rtthread.h>
#include <rtdevice.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "os_support.h"
#include "url.h"
#include "libavutil/log.h"
#include <dfs_fs.h>
#include <dfs_posix.h>
//#include "ff.h"
//#include "diskio.h"
//#include "fsl_sd_disk.h"
/* Some systems may not have S_ISFIFO */
#ifndef S_ISFIFO
#  ifdef S_IFIFO
#    define S_ISFIFO(m) (((m) & S_IFMT) == S_IFIFO)
#  else
#    define S_ISFIFO(m) 0
#  endif
#endif

/* Not available in POSIX.1-1996 */
#ifndef S_ISLNK
#  ifdef S_IFLNK
#    define S_ISLNK(m) (((m) & S_IFLNK) == S_IFLNK)
#  else
#    define S_ISLNK(m) 0
#  endif
#endif

/* Not available in POSIX.1-1996 */
#ifndef S_ISSOCK
#  ifdef S_IFSOCK
#    define S_ISSOCK(m) (((m) & S_IFMT) == S_IFSOCK)
#  else
#    define S_ISSOCK(m) 0
#  endif
#endif
//#define ENOSYS 38
/* standard file protocol */
//AT_NONCACHEABLE_SECTION(static FIL file);
typedef struct FileContext {
    const AVClass *class;
    int fd;
    int trunc;
    int blocksize;
} FileContext;

static const AVClass file_class = {
    .class_name = "file",
    .item_name  = av_default_item_name,
    //.option     = file_options,
    .version    = LIBAVUTIL_VERSION_INT,
};

static int file_read(URLContext *h, unsigned char *buf, int size)
{
    FileContext *c = h->priv_data;
    int ret;
    //size = FFMIN(size, c->blocksize);
    ret = read(c->fd, buf, size);
    return (ret == -1) ? AVERROR(errno) : ret;
}

static int file_write(URLContext *h, const unsigned char *buf, int size)
{
    FileContext *c = h->priv_data;
    int ret;
    //size = FFMIN(size, c->blocksize);
    ret = write(c->fd, buf, size);
    return (ret == -1) ? AVERROR(errno) : ret;
}

static int file_get_handle(URLContext *h)
{
    rt_kprintf("handle\n");
    return 0;
}

static int file_check(URLContext *h, int mask)
{
    int ret = 0;
    rt_kprintf("check\n");
    return ret;
}

static int file_delete(URLContext *h)
{
    rt_kprintf("delete\n");
    return AVERROR(ENOSYS);
}

static int file_move(URLContext *h_src, URLContext *h_dst)
{
    rt_kprintf("move\n");
    return AVERROR(ENOSYS);
}

#if CONFIG_FILE_PROTOCOL

static int file_open(URLContext *h, const char *filename, int flags)
{
    FileContext *c = h->priv_data;
    int access;

    int fd = open(filename, O_RDONLY);
    if(fd < 0)
    {
        return AVERROR(errno);
    }
    c->fd = fd;
    return 0;
}

static int64_t file_seek(URLContext *h, int64_t pos, int whence)
{
    FileContext *c = h->priv_data;
    int64_t ret;
//    if(whence == 2)
//    {
//        length = 2591911;
//        error=f_lseek(&file, pos+length);
//    }
//    else
    if(whence == AVSEEK_SIZE)
    {
        return -1;
    }
    else
    {
        ret = lseek(c->fd, (long)pos, whence);
        return ret < 0 ? AVERROR(errno) : ret;
    }

}

static int file_close(URLContext *h)
{
    FileContext *c = h->priv_data;
    return close(c->fd);
}

static int file_open_dir(URLContext *h)
{
  rt_kprintf("open_dir\n");
  return AVERROR(ENOSYS);

}

static int file_read_dir(URLContext *h, AVIODirEntry **next)
{
     rt_kprintf("read_dir\n");
    return AVERROR(ENOSYS);
}

static int file_close_dir(URLContext *h)
{
    rt_kprintf("open_dir\n");
    return AVERROR(ENOSYS);
}

URLProtocol ff_file_protocol = {
    .name                = "file",
    .url_open            = file_open,
    .url_read            = file_read,
    .url_write           = file_write,
    .url_seek            = file_seek,
    .url_close           = file_close,
    .url_get_file_handle = file_get_handle,
    .url_check           = file_check,
    .url_delete          = file_delete,
    .url_move            = file_move,
    .priv_data_size      = sizeof(FileContext),
    .priv_data_class     = &file_class,
    .url_open_dir        = file_open_dir,
    .url_read_dir        = file_read_dir,
    .url_close_dir       = file_close_dir,
    .default_whitelist   = "file,crypto"
};

#endif /* CONFIG_FILE_PROTOCOL */


