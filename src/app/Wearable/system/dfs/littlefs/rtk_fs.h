
#ifndef ___RTK__FS_H
#define ___RTK__FS_H

#ifdef __cplusplus
extern "C" {
#endif

// #define RTK_FS_LITTLEFS   1
/*********************
 *      INCLUDES
 *********************/
#if (RTK_FS_LITTLEFS == 1)
#include "lfs.h"
#include "lfs_posix.h"
#elif (RTK_FS_ROMFS == 1)

#endif


/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/
// File open flags
enum rtk_fs_open_flags
{
    // open flags

#if (RTK_FS_LITTLEFS == 1)
    RTK_FS_O_RDONLY     = LFS_O_RDONLY,     // 1,         // Open a file as read only
#ifndef LFS_READONLY
    RTK_FS_O_WRONLY     = LFS_O_WRONLY,     // 2,         // Open a file as write only
    RTK_FS_O_RDWR       = LFS_O_RDWR,       // 3,         // Open a file as read and write
    RTK_FS_O_CREAT      = LFS_O_CREAT,      // 0x0100     // Create a file if it does not exist
    RTK_FS_O_EXCL       = LFS_O_EXCL,       // 0x0200,    // Fail if a file already exists
    RTK_FS_O_TRUNC      = LFS_O_TRUNC,      //0x0400,    // Truncate the existing file to zero size
    RTK_FS_O_APPEND     = LFS_O_APPEND,     //0x0800,    // Move to end of file on every write
#endif
#elif (RTK_FS_ROMFS == 1)

#endif

};

enum rtk_fs_whence_flags
{
#if (RTK_FS_LITTLEFS == 1)
    RTK_FS_SEEK_SET     =   LFS_SEEK_SET,  // = 0,   // Seek relative to an absolute position
    RTK_FS_SEEK_CUR     =   LFS_SEEK_CUR,  // = 1,   // Seek relative to the current file position
    RTK_FS_SEEK_END     =   LFS_SEEK_END,  // = 2,   // Seek relative to the end of the file
#elif (RTK_FS_ROMFS == 1)

#endif
};

// Direct type
enum
{

#if (RTK_FS_LITTLEFS == 1)
    RTK_FS_DT_REG        = LFS_TYPE_REG,     // 0x001,
    RTK_FS_DT_DIR        = LFS_TYPE_DIR,     // 0x002,
#elif (RTK_FS_ROMFS == 1)
    // RTK_FS_DT_REG        = LFS_TYPE_REG,     // 0x001,
    // RTK_FS_DT_DIR        = LFS_TYPE_DIR,     // 0x002,
#endif

};
typedef uint8_t rtk_fs_dir_types;


typedef struct
{
    char letter;

    void *fs_hdl;       // fs self handler
    uint32_t mnt_adr;    // fs mount address
    bool (*ready_cb)(void *drv);

    int (*open)(void *drv, const char *pathname, int flags);
    ssize_t (*read)(void *drv, int fd, void *buf, size_t count);
    ssize_t (*write)(void *drv, int fd, const void *buf, size_t count);
    int (*close)(void *drv, int fd);
    int (*lseek)(void *drv, int fd, off_t offset, int whence);
    int (*fsync)(void *drv, int fd);
    int (*remove)(void *drv, const char *pathname);
    int (*rename)(void *drv, const char *oldpath, const char *newpath);

    int (*opendir)(void *drv, const char *name);
#if (RTK_FS_LITTLEFS == 1)
    struct lfs_info *(*readdir)(void *drv, int dirp);
#elif (RTK_FS_ROMFS == 1)

#endif
    int (*closedir)(void *drv, int dirp);

} rtk_fs_drv_t;


typedef struct
{

#if (RTK_FS_LITTLEFS == 1)
    struct lfs_info *dir_info;
#elif (RTK_FS_ROMFS == 1)

#endif
    rtk_fs_dir_types d_type;
    char *d_name;

} rtk_dirent_t;


/**********************
 * GLOBAL PROTOTYPES
 **********************/

char rtk_fs_get_letter(void);

int rtk_fs_init(void);

int rtk_fs_open(const char *pathname, int flags);

ssize_t rtk_fs_read(int fd, void *buf, size_t count);

ssize_t rtk_fs_write(int fd, const void *buf, size_t count);

int rtk_fs_close(int fd);

int rtk_fs_lseek(int fd, off_t offset, int whence);

int rtk_fs_fsync(int fd);

int rtk_fs_remove(const char *pathname);

int rtk_fs_rename(const char *oldpath, const char *newpath);

int rtk_fs_opendir(const char *name);

rtk_dirent_t *rtk_fs_readdir(int dirp);

int rtk_fs_closedir(int dirp);




/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif

