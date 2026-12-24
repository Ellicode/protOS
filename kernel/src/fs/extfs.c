/**
 * @file        extfs.c
 * @brief       EXT filesystem source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <errno.h>
#include <string.h>
#include "fs/extfs.h"
#include "mem/heap.h"
#include "debug/logger.h"
#include "block/part.h"

static int extfs_parse_superblock(partition_t *part, ext_meta_t *meta) {
    if (part == NULL) { return EINVAL; }

    uint32_t sector_size = part->device->sector_size;
    if (sector_size == 0) { return EINVAL; }
    
    uint64_t superblock_lba = 1024 / sector_size;
    uint32_t offset_in_sector = 1024 % sector_size;

    size_t sectors = (sizeof(ext_superblock_t) + sector_size - 1) / sector_size;
    
    if (superblock_lba + sectors > part->end_lba - part->start_lba) { return EINVAL; }

    char *superblock_buf = kalloc(sectors * sector_size);
    if (superblock_buf == NULL) {
        return ENOMEM;
    }

    int superblock_res = part_read(part, superblock_lba, sectors, superblock_buf + offset_in_sector, D_POLL);
    if (superblock_res != 0) {
        kerror("Could not read partition: %s (%d)", strerror(superblock_res), superblock_res);
        kfree(superblock_buf);
        return superblock_res;
    }

    ext_superblock_t *superblock = (ext_superblock_t *)superblock_buf;
    if (superblock == NULL) {
        kfree(superblock_buf);
        return EINVAL;
    }

    if (superblock->signature != EXT_SIGNATURE) {
        kdebug("Invalid EXT signature, skipping");
        kfree(superblock_buf);
        return EINVAL;
    }

    if (superblock->state != EXT_STAT_CLEAN) {
        kwarn("Filesystem is not clean! Mounting as read-only.");
        meta->read_only = true;
    }
    
    if (superblock->inode_size < sizeof(ext_inode_t)) {
        kerror("EXT inode size is too small.");
        kfree(superblock_buf);
        return EINVAL;
    }

    if (superblock->block_count == 0 || superblock->inode_count == 0) {
        kerror("EXT filesystem has no blocks or inodes.");
        kfree(superblock_buf);
        return EINVAL;
    }

    if (superblock->blocks_per_group == 0 || superblock->inodes_per_group == 0) {
        kerror("EXT filesystem has no blocks or inodes per group.");
        kfree(superblock_buf);
        return EINVAL;
    }
    
    if (superblock->log2_block_size > 31) {
        kerror("EXT filesystem block size is too large.");
        kfree(superblock_buf);
        return EINVAL;
    }

    meta->block_count = superblock->block_count;
    meta->inode_count = superblock->inode_count;
    meta->inodes_per_group = superblock->inodes_per_group;

    meta->block_size = 1024U << superblock->log2_block_size;
    meta->inode_size = superblock->inode_size;

    uint32_t blocks_per_group = superblock->blocks_per_group;
    uint32_t first_data_block = meta->block_size == 1024 ? 1 : 0;
    meta->group_count = (meta->block_count - first_data_block + blocks_per_group - 1) / blocks_per_group;

    kdebug("Found EXT superblock \"%s\" (block_size=%d, block_count=%d)", superblock->name, meta->block_size, meta->block_count);

    kfree(superblock_buf);

    return 0;
}

static int extfs_read_blocks(superblock_t *sb, uint64_t block, size_t count, char *buffer) {
    if (sb == NULL || buffer == NULL || count == 0) { return EINVAL; }

    ext_meta_t *meta = (ext_meta_t *)sb->data;

    if (block >= meta->block_count || block + count > meta->block_count) { return EINVAL; }

    uint32_t sector_size = sb->part->device->sector_size;
    uint32_t block_size = meta->block_size;

    uint64_t lba = block * (uint64_t)block_size / sector_size;
    uint64_t offset = block * (uint64_t)block_size % sector_size;

    uint64_t sectors = (offset + (count * (uint64_t)block_size) + sector_size - 1) / sector_size;

    if (lba + sectors >
        sb->part->end_lba - sb->part->start_lba + 1) {
        return EINVAL;
    }

    if (offset == 0 && count * (uint64_t)meta->block_size % sector_size == 0) {
        return part_read(sb->part, lba, sectors, buffer, D_POLL);
    }

    void *tmp = kalloc(sectors * sector_size);
    if (tmp == NULL) {
        return ENOMEM;
    }

    int res = part_read(sb->part, lba, sectors, tmp, D_POLL);
    if (res != 0) {
        kfree(tmp);
        return res;
    }

    memcpy(buffer, (char *)tmp + offset, count * (uint64_t)block_size);
    kfree(tmp);

    return 0;
}

static int extfs_parse_directory(void *buffer, size_t count, ext2_dir_callback_t cb) {
    if (buffer == NULL || count == 0 || cb == NULL) { return EINVAL; }

    off_t offset = 0;
    while (offset < count) {
        ext_dentry_t *dentry = buffer + offset;
        
        if (dentry == NULL || dentry->inode == 0 || dentry->size == 0 || dentry->name_length == 0) { break; }

        int res = cb(dentry);
        if (res != 0) { return res; }

        offset += dentry->size;
    }

    return 0;
}

static int extfs_parse_inode(superblock_t *sb, uint32_t ino, ext_inode_t *out) {
    if (sb == NULL || out == NULL || ino == 0) { return EINVAL; }

    ext_meta_t *meta = (ext_meta_t *)sb->data;

    if (ino > meta->inode_count) { return EINVAL; }

    uint64_t group_id = (ino - 1) / meta->inodes_per_group;
    uint64_t index = (ino - 1) % meta->inodes_per_group;

    if (group_id >= meta->group_count) { return EINVAL; }

    kdebug("group_id=%d, index=%d", group_id, index);

    ext_group_t group = meta->bgdt[group_id];

    if (group.block_bitmap >= meta->block_count || group.inode_bitmap >= meta->block_count || group.inode_table >= meta->block_count) {
        return EINVAL;
    }

    uint64_t inode_offset = index * meta->inode_size;
    uint64_t inode_block = group.inode_table + (inode_offset / meta->block_size);
    uint64_t offset = inode_offset % meta->block_size;

    size_t blocks = (offset + meta->inode_size + meta->block_size - 1) / meta->block_size;

    char *inode_raw = kalloc(blocks * meta->block_size);
    if (inode_raw == NULL) {
        return ENOMEM;
    }

    int res = extfs_read_blocks(sb, inode_block, blocks, inode_raw);
    if (res != 0) {
        kfree(inode_raw);
        return res;
    }

    memcpy(out, inode_raw + offset, sizeof(ext_inode_t));

    kfree(inode_raw);

    return 0;
}

static ssize_t extfs_read_inode(superblock_t *sb, ext_inode_t *inode, void *buffer, size_t count) {
    if (buffer == NULL || inode == NULL) { return -EINVAL; }
    ext_meta_t *meta = sb->data;

    size_t blocks_read = 0;

    // TODO: Make it use count and use the singly, doubly, and triply block pointers.

    for (int i = 0; i < 12; i++) {
        uint64_t addr = inode->blocks[i];
        if (i * meta->block_size >= inode->size_low) { break; }

        char *out = buffer + (blocks_read * meta->block_size);

        kdebug("block %d -> address %d", i, inode->blocks[i]);
        int res = extfs_read_blocks(sb, addr, 1, out);
        if (res != 0) { return res; }
        
        blocks_read++;
    }

    kdebug("block pointers: single=%d, double=%d, triple=%d", inode->single_ibp, inode->double_ibp, inode->triple_ibp);

    return (ssize_t)(blocks_read * meta->block_size);
}

static int extfs_lookup(inode_t *parent, const char *name, inode_t **out) {
    superblock_t *sb = parent->parent_sb;
    ext_inode_t *inode = parent->data;

    
}

const inode_ops_t extfs_ops = {
};

superblock_t *extfs_init(partition_t *part) {
    if (part == NULL) { return NULL; }

    superblock_t *sb = NULL;
    ext_inode_t *root_inode = NULL;
    ext_meta_t *meta = kalloc(sizeof(ext_meta_t));
    if (meta == NULL) {
        goto error;
    }

    int res = extfs_parse_superblock(part, meta);
    if (res != 0) {
        kdebug("Couldn't parse EXT superblock: %s (%d)", strerror(res), res);
        goto error;
    }

    sb = kalloc(sizeof(superblock_t));
    if (sb == NULL) { 
        goto error;
    }
    sb->part    = part;
    sb->data    = meta;
    sb->fs_name = "EXTFS";

    meta->bgdt = kalloc(meta->group_count * sizeof(ext_group_t));
    if (meta->bgdt == NULL) {
        kfree(meta);
        return NULL;
    }

    uint64_t addr = meta->block_size == 1024 ? 2 : 1;
    int bgdt_res = extfs_read_blocks(sb, addr, 1, (char *)meta->bgdt);
    if (bgdt_res != 0) {
        kdebug("Couldn't parse EXT block group descriptor table: %s (%d)", strerror(res), res);
        goto error;
    }

    // Get the root inode

    sb->root = kalloc(sizeof(inode_t));
    if (sb->root == NULL) { goto error; }

    root_inode = kalloc(sizeof(ext_inode_t));
    if (root_inode == NULL) { goto error; }

    int root_res = extfs_parse_inode(sb, EXT_ROOT_INO, root_inode);
    if (root_res != 0) {
        kerror("Couldn't find root inode: %s (%d)", strerror(root_res), root_res);
        goto error;
    }

    sb->root->id        = EXT_ROOT_INO;
    sb->root->type      = S_IFDIR;
    sb->root->parent_sb = sb;
    sb->root->data      = root_inode;
    sb->root->gid       = root_inode->gid;
    sb->root->uid       = root_inode->uid;
    sb->root->ops       = &extfs_ops;
    
    return sb;

    error:
        if (meta != NULL && meta->bgdt != NULL) { kfree(meta->bgdt); }
        if (meta != NULL) { kfree(meta); }
        if (sb != NULL) { kfree(sb); }
        if (root_inode != NULL) { kfree(root_inode); }
        return NULL;
}