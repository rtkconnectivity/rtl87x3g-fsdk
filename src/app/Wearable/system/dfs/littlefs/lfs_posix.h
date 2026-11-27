
#ifndef LFS_POSIX_H__
#define LFS_POSIX_H__

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/
#include "lfs.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/
#ifdef __arm__
typedef int off_t;
typedef size_t ssize_t;
#endif
/**********************
 * GLOBAL PROTOTYPES
 **********************/


int lfs_posix_open(void *lfs, const char *pathname, int flags);

ssize_t lfs_posix_read(void *lfs, int fd, void *buf, size_t count);

ssize_t lfs_posix_write(void *lfs, int fd, const void *buf, size_t count);

int lfs_posix_close(void *lfs, int fd);

int lfs_posix_lseek(void *lfs, int fd, off_t offset, int whence);

int lfs_posix_fsync(void *lfs, int fd);

int lfs_posix_remove(void *lfs, const char *pathname);

int lfs_posix_rename(void *lfs, const char *oldpath, const char *newpath);

int lfs_posix_opendir(void *lfs, const char *name);

struct lfs_info *lfs_posix_readdir(void *lfs, int dirp);

int lfs_posix_closedir(void *lfs, int dirp);


/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif

