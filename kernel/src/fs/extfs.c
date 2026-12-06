/**
 * @file        extfs.c
 * @brief       EXT filesystem source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <string.h>
#include "fs/extfs.h"
#include "mem/heap.h"
#include "debug/logger.h"
#include "block/part.h"

superblock_t *g_extfs_sb;

superblock_t *extfs_init(partition_t *part) {
    if (part == NULL) { return NULL; }

    char *superblock_buf = kalloc(part->device->sector_size * 4);
    if (superblock_buf == NULL) {
        return NULL;
    }

    uint64_t superblock_lba = 1024 / part->device->sector_size;
    if (superblock_lba >= part->end_lba - part->start_lba) {
        kerror("Superblock LBA out of bounds");
        kfree(superblock_buf);
        return NULL;
    }

    size_t superblock_sectors = 1024 / part->device->sector_size;
    int superblock_res = part_read(part, superblock_lba, superblock_sectors, superblock_buf, D_POLL);
    if (superblock_res != 0) {
        kerror("Could not read partition: %s (%d)", superblock_res);
        kfree(superblock_buf);
        return NULL;
    }

    ext_superblock_t *ext_superblock = (ext_superblock_t *)superblock_buf;

    if (ext_superblock->signature != 0xEF53) {
        kdebug("Invalid ext signature, skipping");
        kfree(superblock_buf);
        return NULL;
    }

    g_extfs_sb = kalloc(sizeof(superblock_t));
    if (g_extfs_sb == NULL) { 
        kfree(superblock_buf);
        return NULL;
    }
    g_extfs_sb->part = part;
    g_extfs_sb->data = ext_superblock;

    return NULL;
}