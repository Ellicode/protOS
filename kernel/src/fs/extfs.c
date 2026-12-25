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
#include "utils/align.h"
#include "sched/thread.h"

inode_ops_t extfs_ops = {};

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

    uint16_t flags = (g_curr_thread != NULL && g_curr_thread->proc != NULL) ? 0 : D_POLL;

    if (lba + sectors >
        sb->part->end_lba - sb->part->start_lba + 1) {
        return EINVAL;
    }

    if (offset == 0 && count * (uint64_t)meta->block_size % sector_size == 0) {
        return part_read(sb->part, lba, sectors, buffer, flags);
    }

    void *tmp = kalloc(sectors * sector_size);
    if (tmp == NULL) {
        return ENOMEM;
    }

    int res = part_read(sb->part, lba, sectors, tmp, flags);
    if (res != 0) {
        kfree(tmp);
        return res;
    }

    memcpy(buffer, (char *)tmp + offset, count * (uint64_t)block_size);
    kfree(tmp);

    return 0;
}

static int extfs_parse_directory(void *buffer, size_t count, ext_dir_callback_t cb, ext_dir_callback_ctx_t ctx) {
    if (buffer == NULL || count == 0 || cb == NULL) { return EINVAL; }
    

    off_t offset = 0;
    while (offset < count) {
        ext_dentry_t *dentry = buffer + offset;
        
        if (dentry == NULL || dentry->inode == 0 || dentry->size == 0 || dentry->name_length == 0) { break; }

        int res = cb(dentry, ctx);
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

static int extfs_read_indirect(superblock_t *sb, uint32_t pointer, uint64_t index, uint32_t depth, uint32_t *out) {
    ext_meta_t *meta = sb->data;
    uint64_t pointers = meta->block_size / sizeof(uint32_t);

    if (depth == 0) { return EINVAL; }

    if (pointer == 0) {
        *out = 0;
        return 0;
    }

    uint64_t max_index = index;
    for (uint32_t i = 1; i < depth; i++) {
        max_index /= pointers;
    }
    if (max_index >= pointers) { return EINVAL; }

    uint32_t *table = kalloc(meta->block_size);
    if (table == NULL) { return ENOMEM; }

    int res = extfs_read_blocks(sb, pointer, 1, (char *)table);
    if (res != 0) {
        kfree(table);
        return res;
    }

    if (depth == 1) {
        *out = table[index];
        kfree(table);
        return 0;
    }

    uint64_t next_index = index / pointers;
    uint64_t remainder = index % pointers;
    uint32_t next_pointer = table[next_index];
    kfree(table);

    return extfs_read_indirect(sb, next_pointer, remainder, depth - 1, out);
}

static int extfs_resolve_block(superblock_t *sb, ext_inode_t *inode, uint64_t block, uint32_t *out) {
    ext_meta_t *meta = sb->data;
    uint64_t pointers = meta->block_size / sizeof(uint32_t);

    if (block < 12) {
        *out = inode->blocks[block];
        return 0;
    }

    block -= 12;
    if (block < pointers) {
        return extfs_read_indirect(sb, inode->single_ibp, block, 1, out);
    }

    block -= pointers;
    if (block < pointers * pointers) {
        return extfs_read_indirect(sb, inode->double_ibp, block, 2, out);
    }

    block -= pointers * pointers;
    if (block / pointers / pointers < pointers) {
        return extfs_read_indirect(sb, inode->triple_ibp, block, 3, out);
    }

    return EINVAL;
}

static ssize_t extfs_read_inode(superblock_t *sb, ext_inode_t *inode, void *buffer, size_t count, off_t offset) {
    if (sb == NULL || inode == NULL || (buffer == NULL && count != 0)) { return -EINVAL; }
    if (count == 0) { return 0; }
    if (offset < 0) { return -EINVAL; }

    ext_meta_t *meta = sb->data;
    if (meta == NULL || meta->block_size == 0 || meta->block_size % sizeof(uint32_t) != 0) {
        return -EINVAL;
    }

    uint64_t file_offset = (uint64_t)offset;
    if (file_offset >= inode->size) { return 0; }

    uint64_t remaining = inode->size - file_offset;
    if (count > remaining) { count = (size_t)remaining; }

    char *block_buffer = kalloc(meta->block_size);
    if (block_buffer == NULL) { return -ENOMEM; }

    size_t bytes_read = 0;
    while (bytes_read < count) {
        uint64_t position = file_offset + bytes_read;
        uint64_t block = position / meta->block_size;
        size_t block_offset = position % meta->block_size;
        size_t chunk = meta->block_size - block_offset;
        if (chunk > count - bytes_read) { chunk = count - bytes_read; }

        uint32_t addr = 0;
        int res = extfs_resolve_block(sb, inode, block, &addr);
        if (res != 0) {
            kfree(block_buffer);
            return -res;
        }

        if (addr == 0) {
            memset(buffer + bytes_read, 0, chunk);
        } else {
            res = extfs_read_blocks(sb, addr, 1, block_buffer);
            if (res != 0) {
                kfree(block_buffer);
                return -res;
            }
            memcpy(buffer + bytes_read, block_buffer + block_offset, chunk);
        }

        bytes_read += chunk;
    }

    kfree(block_buffer);
    return (ssize_t)bytes_read;
}

static int dentry_map_type(uint32_t type) {
    switch (type) {
        case EXT_FT_REG_FILE: return S_IFREG;
        case EXT_FT_DIR: return S_IFDIR;
        case EXT_FT_CHRDEV: return S_IFCHR;
        case EXT_FT_BLKDEV: return S_IFBLK;
        case EXT_FT_FIFO: return S_IFIFO;
        case EXT_FT_SOCK: return S_IFSOCK;
        case EXT_FT_SYMLINK: return S_IFLNK;
        default:
            return S_IFUNKNOWN;
    }
}

static int lookup_cb(ext_dentry_t *dentry, ext_dir_callback_ctx_t ctx) {
    char local_name[256];

    if (ctx.name == NULL || ctx.out == NULL) { return EINVAL; }

    memcpy(local_name, dentry->name, dentry->name_length);
    local_name[dentry->name_length] = '\0';

    if (strcmp(ctx.name, local_name) != 0) { return 0; } // Skip if not found

    ext_inode_t *ext_inode = kalloc(sizeof(ext_inode_t));
    if (ext_inode == NULL) { return ENOMEM; }

    int res = extfs_parse_inode(ctx.sb, dentry->inode, ext_inode);
    if (res != 0) {
        kfree(ext_inode);
        return res;
    }

    inode_t *inode = kalloc(sizeof(inode_t));
    if (inode == NULL) {
        kfree(ext_inode);
        return res;
    }

    inode->id           = dentry->inode;
    inode->parent_sb    = ctx.sb;
    inode->type         = dentry_map_type(dentry->type);
    inode->data         = ext_inode;
    inode->gid          = ext_inode->gid;
    inode->uid          = ext_inode->uid;
    inode->ops          = &extfs_ops;
    inode->size         = ext_inode->size;
    inode->ref_count    = 1;

    *ctx.out = inode;

    return 1;
}

static int extfs_lookup(inode_t *inode, const char *name, inode_t **out) {
    if (inode == NULL || name == NULL || out == NULL) { return EINVAL; }

    superblock_t *sb = inode->parent_sb;
    if (sb == NULL) { return EINVAL; }

    ext_meta_t *meta = sb->data;
    if (meta == NULL) { return EINVAL; }

    ext_inode_t *ext_inode = inode->data;
    if (ext_inode == NULL) { return EINVAL; }
    if (ext_inode->size == 0) { return EINVAL; }

    size_t size_aligned = ALIGN_UP(ext_inode->size, meta->block_size);

    void *tmp = kalloc(size_aligned);
    if (tmp == NULL) { return ENOMEM; }

    int res = extfs_read_inode(sb, ext_inode, tmp, size_aligned, 0);
    if (res < 0) {
        kerror("Could not read inode: %s (%d)", strerror(-res), -res);
        kfree(tmp);
        return res;
    }

    int parse_res = extfs_parse_directory(tmp, size_aligned, lookup_cb, (ext_dir_callback_ctx_t) {
        .sb = sb,
        .name = name,
        .out = out,
    });

    if (parse_res == 1) {
        return 0; 
    }

    if (parse_res == 0) {
        kfree(tmp);
        return ENOENT;
    }

    kerror("Could not parse directory: %s (%d)", strerror(parse_res), parse_res);
    kfree(tmp);
    return res;
}

static ssize_t extfs_read(inode_t *inode, void *buffer, size_t count, off_t offset) {
    if (inode == NULL || buffer == NULL) { return -EINVAL; }

    ext_inode_t *ext_inode = inode->data;
    if (inode == NULL) { return -EINVAL; }

    return extfs_read_inode(inode->parent_sb, ext_inode, buffer, count, offset);
}

static void extfs_destroy(inode_t *inode) {
    kfree(inode->data);
    kfree(inode);
}

superblock_t *extfs_init(partition_t *part) {
    if (part == NULL) { return NULL; }

    extfs_ops.read = extfs_read;
    extfs_ops.lookup = extfs_lookup;
    extfs_ops.destroy = extfs_destroy;

    superblock_t *sb = NULL;
    ext_inode_t *root_inode = NULL;
    ext_meta_t *meta = kalloc(sizeof(ext_meta_t));
    if (meta == NULL) {
        goto error;
    }

    int res = extfs_parse_superblock(part, meta);
    if (res != 0) {
        kerror("Couldn't parse EXT superblock: %s (%d)", strerror(res), res);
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
        kerror("Couldn't parse EXT block group descriptor table: %s (%d)", strerror(bgdt_res), bgdt_res);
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
    sb->root->size      = root_inode->size;
    sb->root->ref_count = 1;
    
    return sb;

    error:
        if (meta != NULL && meta->bgdt != NULL) { kfree(meta->bgdt); }
        if (meta != NULL) { kfree(meta); }
        if (sb != NULL) { kfree(sb); }
        if (root_inode != NULL) { kfree(root_inode); }
        return NULL;
}