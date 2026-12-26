/**
 * @file        vfs.h
 * @brief       Virtual filesystem header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include "block/part.h"

#define PATH_MAX    4096
#define PATH_DELIM  '/'
#define INODES_MAX  1024

#define S_IFUNKNOWN (0000000)
#define S_IFMT      (0170000) 
#define S_IFSOCK    (0140000) // Socket
#define S_IFLNK     (0120000) // Symbolic link
#define S_IFREG     (0100000) // Regular file
#define S_IFBLK     (0060000) // Block device
#define S_IFDIR     (0040000) // Directory
#define S_IFCHR     (0020000) // Character device
#define S_IFIFO     (0010000) // FIFO

typedef struct inode_t inode_t;

typedef struct file_descriptor_t {
    inode_t     *inode;
    off_t       off;
    uint16_t    flags;

    int         instances;
} file_descriptor_t;

typedef struct inode_ops_t {
    int (*lookup) (inode_t *inode, const char *name, inode_t *out);
    void (*destroy) (inode_t *inode);

    ssize_t (*read) (inode_t *inode, void *buffer, size_t count, off_t offset);
    ssize_t (*write) (inode_t *inode, const void *buffer, size_t count, off_t offset);
} inode_ops_t;

typedef struct sb_ops_t {

} sb_ops_t;

typedef struct inode_t {
    ino_t               id;

    off_t               size;
    mode_t              type;

    mode_t              mode;
    uid_t               uid;
    gid_t               gid;

    int                 ref_count;

    const inode_ops_t   *ops;    
    struct superblock_t *parent_sb;
    struct superblock_t *child_sb;

    void                *data;
} inode_t;

typedef struct superblock_t {
    char                *fs_name;

    inode_t             *root;
    partition_t         *part;

    const sb_ops_t      *ops;
    
    void                *data;
} superblock_t;

typedef struct mount_t {
    superblock_t    *parent_sb;
    ino_t            mount_point;

    superblock_t    *child_sb;

    struct mount_t  *next;
    struct mount_t  *prev;
} mount_t;

extern superblock_t *g_rootfs;

int kopen(inode_t *parent, const char *path, uint16_t oflag, file_descriptor_t **fd);
int kclose(file_descriptor_t *fd);
ssize_t kread(file_descriptor_t *fd, void *buffer, size_t count);
ssize_t kwrite(file_descriptor_t *fd, const void *buffer, size_t count);

int vfs_init();