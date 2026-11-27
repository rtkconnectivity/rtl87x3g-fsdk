/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_HONEY_GUI || F_APP_RVD_FEATURE_SUPPORT
#include "guidef.h"
#include "gui_port.h"
#include "gui_vfs.h"
#include "gui_vfs_generic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#ifdef CONFIG_SOC_SERIES_RTL8773E
/* RTL8773E filesystem adapter - using stdio for simplicity */

/* Simple file handle structure */
typedef struct
{
    FILE *fp;
    char path[256];
} fs_file_handle_t;

static void *fs_stdio_open(const char *path, int flags)
{
    const char *mode = "rb";

    /* Convert VFS flags to stdio mode */
    if (flags & 0x02)    /* GUI_VFS_WRITE */
    {
        if (flags & 0x08)    /* GUI_VFS_APPEND */
        {
            mode = "ab";
        }
        else if (flags & 0x04)      /* GUI_VFS_CREATE */
        {
            mode = "wb";
        }
        else
        {
            mode = "r+b";
        }
    }
    else if (flags & 0x01)      /* GUI_VFS_READ */
    {
        mode = "rb";
    }

    FILE *fp = fopen(path, mode);
    if (!fp) { return NULL; }

    fs_file_handle_t *handle = (fs_file_handle_t *)malloc(sizeof(fs_file_handle_t));
    if (!handle)
    {
        fclose(fp);
        return NULL;
    }

    handle->fp = fp;
    strncpy(handle->path, path, sizeof(handle->path) - 1);
    handle->path[sizeof(handle->path) - 1] = '\0';

    return handle;
}

static int fs_stdio_close(void *file)
{
    if (!file) { return -1; }

    fs_file_handle_t *handle = (fs_file_handle_t *)file;
    int ret = fclose(handle->fp);
    free(handle);
    return ret;
}

static int fs_stdio_read(void *file, void *buf, size_t size)
{
    if (!file || !buf) { return -1; }

    fs_file_handle_t *handle = (fs_file_handle_t *)file;
    return fread(buf, 1, size, handle->fp);
}

static int fs_stdio_write(void *file, const void *buf, size_t size)
{
    if (!file || !buf) { return -1; }

    fs_file_handle_t *handle = (fs_file_handle_t *)file;
    return fwrite(buf, 1, size, handle->fp);
}

static int fs_stdio_seek(void *file, int offset, int whence)
{
    if (!file) { return -1; }

    fs_file_handle_t *handle = (fs_file_handle_t *)file;
    if (fseek(handle->fp, offset, whence) != 0) { return -1; }
    return ftell(handle->fp);
}

static int fs_stdio_tell(void *file)
{
    if (!file) { return -1; }

    fs_file_handle_t *handle = (fs_file_handle_t *)file;
    return ftell(handle->fp);
}

/* Directory operations - stub implementation for RTL8773E */
static void *fs_stdio_opendir(const char *path)
{
    (void)path;
    return NULL;  /* Directory operations not supported */
}

static int fs_stdio_closedir(void *dir)
{
    (void)dir;
    return -1;
}

static int fs_stdio_readdir(void *dir, char *name, size_t name_size, int *is_dir, size_t *size)
{
    (void)dir; (void)name; (void)name_size; (void)is_dir; (void)size;
    return -1;
}

static int fs_stdio_stat(const char *path, int *is_dir, size_t *size)
{
    /* Try to open file to check if it exists */
    FILE *fp = fopen(path, "rb");
    if (!fp) { return -1; }

    /* Get file size */
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fclose(fp);

    if (is_dir)
    {
        *is_dir = 0;  /* Assume it's a file */
    }

    if (size)
    {
        *size = (file_size >= 0) ? (size_t)file_size : 0;
    }

    return 0;
}

static const gui_fs_adapter_t posix_adapter =
{
    .fs_open = fs_stdio_open,
    .fs_close = fs_stdio_close,
    .fs_read = fs_stdio_read,
    .fs_write = fs_stdio_write,
    .fs_seek = fs_stdio_seek,
    .fs_tell = fs_stdio_tell,
    .fs_opendir = fs_stdio_opendir,
    .fs_readdir = fs_stdio_readdir,
    .fs_closedir = fs_stdio_closedir,
    .fs_stat = fs_stdio_stat
};

#elif CONFIG_SOC_SERIES_RTL87X3G
/* RTL87X3G stub implementation - filesystem not supported */
static void *fs_stub_open(const char *path, int flags)
{
    (void)path; (void)flags;
    return NULL;
}

static int fs_stub_close(void *file)
{
    (void)file;
    return -1;
}

static int fs_stub_read(void *file, void *buf, size_t size)
{
    (void)file; (void)buf; (void)size;
    return -1;
}

static int fs_stub_write(void *file, const void *buf, size_t size)
{
    (void)file; (void)buf; (void)size;
    return -1;
}

static int fs_stub_seek(void *file, int offset, int whence)
{
    (void)file; (void)offset; (void)whence;
    return -1;
}

static int fs_stub_tell(void *file)
{
    (void)file;
    return -1;
}

static void *fs_stub_opendir(const char *path)
{
    (void)path;
    return NULL;
}

static int fs_stub_closedir(void *dir)
{
    (void)dir;
    return -1;
}

static int fs_stub_readdir(void *dir, char *name, size_t name_size, int *is_dir, size_t *size)
{
    (void)dir; (void)name; (void)name_size; (void)is_dir; (void)size;
    return -1;
}

static int fs_stub_stat(const char *path, int *is_dir, size_t *size)
{
    (void)path; (void)is_dir; (void)size;
    return -1;
}

static const gui_fs_adapter_t posix_adapter =
{
    .fs_open = fs_stub_open,
    .fs_close = fs_stub_close,
    .fs_read = fs_stub_read,
    .fs_write = fs_stub_write,
    .fs_seek = fs_stub_seek,
    .fs_tell = fs_stub_tell,
    .fs_opendir = fs_stub_opendir,
    .fs_readdir = fs_stub_readdir,
    .fs_closedir = fs_stub_closedir,
    .fs_stat = fs_stub_stat
};
#endif

void gui_port_fs_init(void)
{
    /* Initialize VFS */
    gui_vfs_init();
#if (F_APP_RVD_FEATURE_SUPPORT == 1)
#define ROMFS_RVD_BASE_ADDR   0x02400000  // RVD 
#define ROMFS_RVD_OFFSET      0x0000F000

    gui_vfs_mount_romfs("/rom", (const void *)ROMFS_RVD_BASE_ADDR, ROMFS_RVD_OFFSET);
#else
    gui_vfs_mount_romfs("/rom", 0x00, 0);
#endif

    /* Mount current directory using generic adapter (as example) */
    gui_vfs_mount_generic("/vfs_adapter", ".", &posix_adapter);
}
#endif