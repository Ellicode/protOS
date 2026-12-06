/**
 * @file        extfs.h
 * @brief       EXT filesystem header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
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
} __attribute__((packed)) ext_superblock_t;

superblock_t *extfs_init(partition_t *part);