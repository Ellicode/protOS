/**
 * @file        extfs.h
 * @brief       EXT filesystem header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stdbool.h>
#include "fs/vfs.h"
#include "block/guid.h"
#include "block/part.h"

enum {
    EXT_STAT_CLEAN = 1,
    EXT_STAT_ERROR = 2,
};

enum {
    EXT_HANDLER_IGNORE  = 1,
    EXT_HANDLER_REMOUNT = 2,
    EXT_HANDLER_PANIC   = 3,
};

enum {
    EXT_FT_UNKNOWN  = 0,
    EXT_FT_REG_FILE = 1,
    EXT_FT_DIR      = 2,
    EXT_FT_CHRDEV   = 3,
    EXT_FT_BLKDEV   = 4,
    EXT_FT_FIFO     = 5,
    EXT_FT_SOCK     = 6,
    EXT_FT_SYMLINK  = 7,
};

#define EXT_ROOT_INO    2
#define EXT_SIGNATURE   0xEF53
#define EXT_SECTOR_SIZE 512

typedef struct ext_superblock_t {
    uint32_t    inode_count;
    uint32_t    block_count;
    uint32_t    user_block_count;
    uint32_t    unalloc_block_count;
    uint32_t    unalloc_inode_count;
    uint32_t    superblock_lba;
    uint32_t    log2_block_size;
    uint32_t    log2_frag_size;
    uint32_t    blocks_per_group;
    uint32_t    frags_per_group;
    uint32_t    inodes_per_group;
    uint32_t    last_mount;
    uint32_t    last_write;
    uint16_t    num_mounts_since_fsck;
    uint16_t    num_mounts_before_fsck;
    uint16_t    signature;
    uint16_t    state;
    uint16_t    error_handler;
    uint16_t    version_min;
    uint32_t    last_fsck;
    uint32_t    fsck_interval;
    uint32_t    os_id;
    uint32_t    version_maj;
    uint16_t    uid;
    uint16_t    gid;

    // Extended superblock fields
    uint32_t    first_inode;
    uint16_t    inode_size;
    uint16_t    superblock_group;
    uint32_t    opt_features;
    uint32_t    req_features;
    uint32_t    ro_features;
    guid_t      id;
    char        name[16];
    char        path[16];
    uint32_t    compression;
    uint8_t     prealloc_file_block_count;
    uint8_t     prealloc_dir_block_count;
    uint16_t    reserved;
    guid_t      journal_id;
    uint32_t    journal_inode;
    uint32_t    journal_dev;
    uint32_t    orphan_h;
} __attribute__((packed, aligned(4))) ext_superblock_t;

typedef struct ext_inode_t {
    uint16_t    type;
    uint16_t    uid;
    uint32_t    size;
    uint32_t    accessed_time;
    uint32_t    created_time;
    uint32_t    modified_time;
    uint32_t    deleted_time;
    uint16_t    gid;
    uint16_t    link_count;
    uint32_t    sector_count;
    uint32_t    flags;
    uint32_t    os_specific_1;
    uint32_t    blocks[12];
    uint32_t    single_ibp;
    uint32_t    double_ibp;
    uint32_t    triple_ibp;
    uint32_t    generation;
    uint32_t    attr_block; // version >= 1
    uint32_t    size_upper; // version >= 1
    uint32_t    frag_block;
    char        os_specific_2[12];
} __attribute__((packed, aligned(4))) ext_inode_t;

typedef struct ext_dentry_t {
    uint32_t    inode;
    uint16_t    size;
    uint8_t     name_length;
    uint8_t     type;
    char        name[];
} __attribute__((packed, aligned(4))) ext_dentry_t;


typedef struct ext_group_t {
    uint32_t    block_bitmap;
    uint32_t    inode_bitmap;
    uint32_t    inode_table;
    uint16_t    unalloc_block_count;
    uint16_t    unalloc_inode_count;
    uint16_t    directory_count;
    char        reserved[14];
} __attribute__((packed, aligned(4))) ext_group_t; 


typedef struct ext_meta_t {
    uint32_t    block_count;
    uint32_t    group_count;
    uint32_t    inode_count;
    
    uint32_t    inodes_per_group;
    uint32_t    block_size;
    uint32_t    inode_size;
    bool        read_only;

    ext_group_t *bgdt;
} ext_meta_t;

typedef struct ext_dir_callback_ctx_t {
    superblock_t    *sb;
    const char      *name;
    inode_t         **out;
} ext_dir_callback_ctx_t;

typedef int (*ext_dir_callback_t)(ext_dentry_t *dentry, ext_dir_callback_ctx_t ctx);

superblock_t *extfs_init(partition_t *part);