/*
 * The little filesystem posix interface
 *
 *  By Realtek
 */

/*********************
 *      INCLUDES
 *********************/

#include <stdio.h>
#include "lfs.h"
#include "lfs_posix.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/


/**********************
 * GLOBAL PROTOTYPES
 **********************/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

/**********************
 *   STATIC FUNCTIONS
 **********************/
// Open a file
//
// The mode that the file is opened in is determined by the flags, which
// are values from the enum lfs_open_flags that are bitwise-ored together.
//
// Returns a negative error code on failure.
// int lfs_file_open(lfs_t *lfs, lfs_file_t *file, const char *path, int flags);

int lfs_posix_open(void *lfs, const char *pathname, int flags)
{
    int res = -1;
    lfs_file_t *file = (lfs_file_t *)malloc(sizeof(lfs_file_t));

    if (file)
    {
        memset((void *)file, 0x0, sizeof(lfs_file_t));
        res = lfs_file_open((lfs_t *)lfs, file, pathname, flags);
        if (res >= 0)
        {
            return (int)file;
        }
        free(file);
    }
    return res;
}


// Read data from file
//
// Takes a buffer and size indicating where to store the read data.
// Returns the number of bytes read, or a negative error code on failure.
// lfs_ssize_t lfs_file_read(lfs_t *lfs, lfs_file_t *file,
//         void *buffer, lfs_size_t size);

size_t lfs_posix_read(void *lfs, int fd, void *buf, size_t count)
{
    ssize_t rd_len = -1;
    lfs_file_t *file = (lfs_file_t *)fd;

    rd_len = lfs_file_read((lfs_t *)lfs, file, buf, (lfs_size_t)count);
    return rd_len;
}

// Write data to file
//
// Takes a buffer and size indicating the data to write. The file will not
// actually be updated on the storage until either sync or close is called.
//
// Returns the number of bytes written, or a negative error code on failure.
// lfs_ssize_t lfs_file_write(lfs_t *lfs, lfs_file_t *file,
//         const void *buffer, lfs_size_t size);

size_t lfs_posix_write(void *lfs, int fd, const void *buf, size_t count)
{
    ssize_t wr_len = -1;
    lfs_file_t *file = (lfs_file_t *)fd;

    wr_len = lfs_file_write((lfs_t *)lfs, file, buf, (lfs_size_t)count);
    return wr_len;
}

// Close a file
//
// Any pending writes are written out to storage as though
// sync had been called and releases any allocated resources.
//
// Returns a negative error code on failure.
// int lfs_file_close(lfs_t *lfs, lfs_file_t *file);

int lfs_posix_close(void *lfs, int fd)
{
    int res = -1;
    lfs_file_t *file = (lfs_file_t *)fd;

    if (file > 0)
    {
        res = lfs_file_close((lfs_t *)lfs, file);
        free(file);
    }
    return res;
}


// Change the position of the file
//
// The change in position is determined by the offset and whence flag.
// Returns the new position of the file, or a negative error code on failure.
// lfs_soff_t lfs_file_seek(lfs_t *lfs, lfs_file_t *file,
//         lfs_soff_t off, int whence);

int lfs_posix_lseek(void *lfs, int fd, off_t offset, int whence)
{
    int off = -1;
    lfs_file_t *file = (lfs_file_t *)fd;

    off = lfs_file_seek((lfs_t *)lfs, file, offset, whence);
    return off;
}


// Synchronize a file on storage
//
// Any pending writes are written out to storage.
// Returns a negative error code on failure.
// int lfs_file_sync(lfs_t *lfs, lfs_file_t *file);


int lfs_posix_fsync(void *lfs, int fd)
{
    int res = -1;
    lfs_file_t *file = (lfs_file_t *)fd;

    res = lfs_file_sync((lfs_t *)lfs, file);
    return res;
}


// Removes a file or directory
//
// If removing a directory, the directory must be empty.
// Returns a negative error code on failure.
// int lfs_remove(lfs_t *lfs, const char *path);
int lfs_posix_remove(void *lfs, const char *pathname)
{
    int res = -1;

    res = lfs_remove((lfs_t *)lfs, pathname);
    return res;
}

// Rename or move a file or directory
//
// If the destination exists, it must match the source in type.
// If the destination is a directory, the directory must be empty.
//
// Returns a negative error code on failure.
// int lfs_rename(lfs_t *lfs, const char *oldpath, const char *newpath);
int lfs_posix_rename(void *lfs, const char *oldpath, const char *newpath)
{
    int res = -1;

    res = lfs_rename((lfs_t *)lfs, oldpath, newpath);
    return res;
}


// Open a directory
//
// Once open a directory can be used with read to iterate over files.
// Returns a negative error code on failure.
// int lfs_dir_open(lfs_t *lfs, lfs_dir_t *dir, const char *path);

int lfs_posix_opendir(void *lfs, const char *name)
{
    int res = -1;
    lfs_dir_t *dir = (lfs_dir_t *)malloc(sizeof(lfs_dir_t));

    if (dir)
    {
        res = lfs_dir_open((lfs_t *)lfs, dir, name);
        if (res >= 0)
        {
            return (int)dir;
        }
        free(dir);
    }
    return res;
}


// Read an entry in the directory
//
// Fills out the info structure, based on the specified file or directory.
// Returns a positive value on success, 0 at the end of directory,
// or a negative error code on failure.
// int lfs_dir_read(lfs_t *lfs, lfs_dir_t *dir, struct lfs_info *info);

static struct lfs_info lfs_info_internal;
struct lfs_info *lfs_posix_readdir(void *lfs, int dirp)
{
    int res = -1;
    lfs_dir_t *dir = (lfs_dir_t *)dirp;

    res = lfs_dir_read((lfs_t *)lfs, dir, &lfs_info_internal);
    if (res > 0)
    {
        return &lfs_info_internal;
    }
    return NULL;
}


// Close a directory
//
// Releases any allocated resources.
// Returns a negative error code on failure.
// int lfs_dir_close(lfs_t *lfs, lfs_dir_t *dir);
int lfs_posix_closedir(void *lfs, int dirp)
{
    int res = -1;

    if (dirp > 0)
    {
        res = lfs_dir_close((lfs_t *)lfs, (lfs_dir_t *)dirp);
        free((void *)dirp);
    }
    return res;
}



