/*********************
 *      INCLUDES
 *********************/
#include <stdio.h>


#include "rtk_fs.h"


#include "lfs.h"
#include "lfs_posix.h"


#if (defined __WIN32)
#include <dirent.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#elif (defined __arm__)
#include "trace.h"
#include "flash_nor_device.h"

#endif
/*********************
 *      DEFINES
 *********************/
#define RTK_FS_LETTER       'L'
#define RTK_FS_MNT_ADDR     (uint32_t)(0x04600000)

/**********************
 *      TYPEDEFS
 **********************/



/**********************
 *  STATIC PROTOTYPES
 **********************/


static int lfs_port_read(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, void *buffer,
                         lfs_size_t size);
static int lfs_port_prog(const struct lfs_config *c, lfs_block_t block, lfs_off_t off,
                         const void *buffer, lfs_size_t size);
static int lfs_port_erase(const struct lfs_config *c, lfs_block_t block);
static int lfs_port_sync(const struct lfs_config *c);
/**********************
 *  STATIC VARIABLES
 **********************/
#if (RTK_FS_LITTLEFS == 1)
#define MAX_LFS_SIZE     (1024 * 500)
#ifdef __WIN32
#define LV_ROOT_PATH "realgui\\example\\screen_lvgl\\root_lfs\\root_p.bin"
static uint8_t lfs_buffer[MAX_LFS_SIZE];
static FILE *lfs_root_f;  // littlefs image file handle
#endif

const static struct lfs_config cfg =
{
    .read = lfs_port_read,
    .prog = lfs_port_prog,
    .erase = lfs_port_erase,
    .sync = lfs_port_sync,

    .read_size = 16,
    .prog_size = 16,
    .block_size = 4096,
    .block_count = MAX_LFS_SIZE / 4096,
    .cache_size = 4096,
    .block_cycles = 500,

    .lookahead_size = 32,
};

static lfs_t lfs;
static rtk_fs_drv_t drv_fs =
{
    .letter = RTK_FS_LETTER,
    .mnt_adr = RTK_FS_MNT_ADDR,
    .fs_hdl = &lfs,

    .ready_cb = NULL,
    .open = lfs_posix_open,
    .close = lfs_posix_close,
    .read = lfs_posix_read,
    .write = lfs_posix_write,
    .lseek = lfs_posix_lseek,
    .fsync = lfs_posix_fsync,
    .remove = lfs_posix_remove,
    .rename = lfs_posix_rename,

    .opendir = lfs_posix_opendir,
    .readdir = lfs_posix_readdir,

    .closedir = lfs_posix_closedir,

};
#elif (RTK_FS_ROMFS == 1)

#endif
/**********************
 * GLOBAL PROTOTYPES
 **********************/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

static int rt_fs_littlefs_init(void)
{
#ifdef __WIN32
    lfs_root_f = fopen(LV_ROOT_PATH, "r+");
    while (lfs_root_f == NULL)
    {
        perror("Error opening file");
        lfs_root_f = fopen(LV_ROOT_PATH, "w");
        if (lfs_root_f)
        {
            printf("File created successfully.\n");
            fclose(lfs_root_f);
        }
        else
        {
            perror("Failed to create the file");
            return EXIT_FAILURE;
        }
        lfs_root_f = fopen(LV_ROOT_PATH, "r+");
    }

    int ret = fread(lfs_buffer, 1, MAX_LFS_SIZE - 1, lfs_root_f);
    if (ret == 0 && ferror(lfs_root_f))
    {
        perror("Error reading file");
        fclose(lfs_root_f);
        return EXIT_FAILURE;
    }
    // mount on buffer
    drv_fs.mnt_adr = lfs_buffer;
#endif

    int err = lfs_mount(drv_fs.fs_hdl, &cfg);
    if (err)
    {
        // gui_log("mount failed --> format\n");
        DBG_DIRECT("mount failed --> format\n");
        err = lfs_format(drv_fs.fs_hdl, &cfg);
        err = lfs_mount(drv_fs.fs_hdl, &cfg);
    }
    return err;
}

static int rt_fs_romfs_init(void)
{
    int err = -1;

    return err;
}


/**********************
 *   STATIC FUNCTIONS
 **********************/
#include "drv_flash.h"

#if (RTK_FS_LITTLEFS == 1)
/*Initialize your Storage device and File system.*/
static int lfs_port_read(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, void *buffer,
                         lfs_size_t size)
{
    int res;
#ifdef  __WIN32
    memcpy(buffer, drv_fs.mnt_adr + c->block_size * block + off, size);
#else
    memcpy(buffer, (void *)(drv_fs.mnt_adr + c->block_size * block + off), size);
    // res = flash_nor_read_locked(drv_fs.mnt_adr + c->block_size * block + off, (uint8_t *)buffer, size);
    // if (res != FLASH_NOR_RET_SUCCESS)
    // {
    //     DBG_DIRECT("flash rd 0x%x -> 0x%x sz %d,  error:%d\n", drv_fs.mnt_adr + c->block_size * block + off,
    //                buffer, size, res);
    // }
#endif
#if 0
    uint8_t *p = buffer;
    for (uint8_t i = 0; i < size; i++)
    {
        printf("%x ", p[i]);
    }
    printf("\n");
    printf("rd 0x%x\n", drv_fs.mnt_adr + c->block_size * block + off);
    printf("\n");
#endif
    return LFS_ERR_OK;
}
static int lfs_port_prog(const struct lfs_config *c, lfs_block_t block, lfs_off_t off,
                         const void *buffer, lfs_size_t size)
{
    int res;
#if 0
    uint8_t *p = buffer;
    for (uint8_t i = 0; i < size; i++)
    {
        printf("%x ", p[i]);
    }
    printf("\n");
    printf("wr 0x%x\n", drv_fs.mnt_adr + c->block_size * block + off);
    printf("\n");
#endif

#ifdef  __WIN32
    memcpy(drv_fs.mnt_adr + c->block_size * block + off, buffer, size);
#else
    res = flash_nor_write_locked(drv_fs.mnt_adr + c->block_size * block + off, (uint8_t *)buffer, size);
    // realtek_flash_write(drv_fs.mnt_adr + c->block_size * block + off, (uint8_t *)buffer, size);
    if (res != FLASH_NOR_RET_SUCCESS)
    {
        DBG_DIRECT("flash wr 0x%x -> 0x%x sz %d, error:%d\n", buffer,
                   drv_fs.mnt_adr + c->block_size * block + off, size, res);
    }
#endif
    return LFS_ERR_OK;
}
static int lfs_port_erase(const struct lfs_config *c, lfs_block_t block)
{
    int res;
#ifdef  __WIN32
    memset(drv_fs.mnt_adr + c->block_size * block, c->block_size, 0);
#else
    // 4K
    res = flash_nor_erase_locked(drv_fs.mnt_adr + c->block_size * block, FLASH_NOR_ERASE_SECTOR);
    // realtek_flash_erase(drv_fs.mnt_adr + c->block_size * block, 4096);
    if (res != FLASH_NOR_RET_SUCCESS)
    {
        DBG_DIRECT("flash erase 0x%x error:%d\n", drv_fs.mnt_adr + c->block_size * block, res);
    }
#endif
    return LFS_ERR_OK;
}
static int lfs_port_sync(const struct lfs_config *c)
{
#ifdef __WIN32
    fseek(lfs_root_f, 0, SEEK_SET);
    fwrite(drv_fs.mnt_adr, 1, MAX_LFS_SIZE - 1, lfs_root_f);
    fclose(lfs_root_f);
    lfs_root_f = fopen(LV_ROOT_PATH, "r+");
    if (lfs_root_f == NULL)
    {
        perror("Error opening file");
    }
#endif
    return LFS_ERR_OK;
}

#elif (RTK_FS_ROMFS == 1)

#endif


char rtk_fs_get_letter(void)
{
    return RTK_FS_LETTER;
}

int rtk_fs_init(void)
{
    int res = -1;
#if (RTK_FS_LITTLEFS == 1)
    res = rt_fs_littlefs_init();
#elif (RTK_FS_ROMFS == 1)
    res = rt_fs_romfs_init();
#endif
    return res;
}



/**
 * Skip the driver letter and the possible : after the letter
 * @param path path string (E.g. S:/folder/file.txt  and  /folder/file.txt)
 * @return pointer to the beginning of the real path (E.g. /folder/file.txt)
 */
static const char *rtk_fs_get_realpath(const char *path)
{
    /* only one fs, so only check this letter */
    if (path[0] == drv_fs.letter)
    {
        path++;
        if (*path == ':')
        {
            path++;
        }
    }
    if (path[0] == '/')
    {
        return path;
    }
    else
    {
        // "F:file.txt" is not acceptable.
        path = NULL;
    }

    return path;
}


int rtk_fs_open(const char *pathname, int flags)
{
    int res = -1;
    const char *path = NULL;

    path = rtk_fs_get_realpath(pathname);
    if (path)
    {
        res = drv_fs.open(drv_fs.fs_hdl, path, flags);
    }
    return res;
}


ssize_t rtk_fs_read(int fd, void *buf, size_t count)
{
    return drv_fs.read(drv_fs.fs_hdl, fd, buf, count);
}

ssize_t rtk_fs_write(int fd, const void *buf, size_t count)
{
    return drv_fs.write(drv_fs.fs_hdl, fd, buf, count);
}

int rtk_fs_close(int fd)
{
    return drv_fs.close(drv_fs.fs_hdl, fd);
}

int rtk_fs_lseek(int fd, off_t offset, int whence)
{
    return drv_fs.lseek(drv_fs.fs_hdl, fd, offset, whence);
}

int rtk_fs_fsync(int fd)
{
    return drv_fs.fsync(drv_fs.fs_hdl, fd);
}

int rtk_fs_remove(const char *pathname)
{
    int res = -1;
    const char *path = NULL;

    path = rtk_fs_get_realpath(pathname);
    if (path)
    {
        res = drv_fs.remove(drv_fs.fs_hdl, path);
    }
    return res;
}

int rtk_fs_rename(const char *oldpath, const char *newpath)
{
    int res = -1;
    const char *old_path = NULL;
    const char *new_path = NULL;

    old_path = rtk_fs_get_realpath(oldpath);
    new_path = rtk_fs_get_realpath(newpath);
    if (old_path && new_path)
    {
        res = drv_fs.rename(drv_fs.fs_hdl, old_path, new_path);
    }
    return res;
}

int rtk_fs_opendir(const char *name)
{
    int res = -1;
    const char *path = NULL;

    path = rtk_fs_get_realpath(name);
    if (path)
    {
        res = drv_fs.opendir(drv_fs.fs_hdl, path);
    }
    return res;
}

static rtk_dirent_t rtk_dirent;
rtk_dirent_t *rtk_fs_readdir(int dirp)
{
    rtk_dirent_t *dir = NULL;  // end of dir or error
#if (RTK_FS_LITTLEFS == 1)
    struct lfs_info *dir_info = drv_fs.readdir(drv_fs.fs_hdl, dirp);

    if (dir_info > 0)
    {
        rtk_dirent.dir_info = dir_info;
        rtk_dirent.d_type = dir_info->type;
        rtk_dirent.d_name = dir_info->name;
        // gui_log("type %d, name %s\n", rtk_dirent.d_type, rtk_dirent.d_name);
        dir = &rtk_dirent;
    }

#elif (RTK_FS_ROMFS == 1)

#endif
    return dir;
}

int rtk_fs_closedir(int dirp)
{
    return drv_fs.closedir(drv_fs.fs_hdl, dirp);
}


