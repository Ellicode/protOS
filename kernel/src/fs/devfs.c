/**
 * @file        devfs.c
 * @brief       Virtual device filesystem source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <errno.h>
#include <string.h>
#include "mem/heap.h"
#include "fs/devfs.h"
#include "fs/vfs.h"
#include "drivers/tty.h"
#include "debug/logger.h"

superblock_t *g_devfs_sb;
devfs_node_t *g_devfs_root;

static devfs_node_t *devfs_find_child(devfs_node_t *parent, const char *name) {
    if (strcmp(name, "..") == 0) { return parent->parent; }

    for (devfs_node_t *child = parent->child; child; child = child->next) {
        if (strcmp(child->name, name) == 0) { return child; }
    }

    return NULL;
}

static int devfs_lookup(inode_t *parent, const char *name, inode_t **out) {
    devfs_node_t *node = parent->data;
    devfs_node_t *out_node = devfs_find_child(node, name);
    if (out_node == NULL) { return ENOENT; }
    *out = &out_node->inode;
    return 0;
}

static ssize_t devfs_write(file_descriptor_t *fd, const void *buffer, size_t count) {
    if (fd == NULL || buffer == NULL) { return -1; }
    devfs_node_t *node = fd->inode->data;
    return node->ops->write(fd, buffer, count);
}

static ssize_t devfs_read(file_descriptor_t *fd, void *buffer, size_t count) {
    if (fd == NULL || buffer == NULL) { return -1; }
    devfs_node_t *node = fd->inode->data;
    return node->ops->read(fd, buffer, count);
}

devfs_node_t *devfs_create_node(devfs_node_t *parent, char *name, const file_ops_t *ops) {
    devfs_node_t *node = kalloc(sizeof(devfs_node_t));
    if (node == NULL) { return NULL; }

    node->parent            = parent;
    node->ops               = ops;
    node->name              = name;
    node->inode.type        = S_IFREG;
    node->inode.size        = 0;
    node->inode.data        = node;
    node->inode.parent_sb   = g_devfs_sb;
    node->inode.id          = ++g_curr_ino;
    
    node->next              = parent->child;
    parent->child           = node;
    
    return node;
}

static ssize_t null_read(file_descriptor_t *fd, void *buffer, size_t count) {
    (void)fd; (void)buffer; (void)count;
    return 0;
}

static ssize_t null_write(file_descriptor_t *fd, const void *buffer, size_t count) {
    (void)fd; (void)buffer;
    return (ssize_t)count;
}

file_ops_t null_ops = {
    .read = null_read,
    .write = null_write,
};

superblock_t *devfs_init() {
    g_devfs_root = kalloc(sizeof(devfs_node_t));
    g_devfs_root->inode.type        = S_IFDIR;
    g_devfs_root->inode.data        = g_devfs_root;
    g_devfs_root->inode.id          = ++g_curr_ino;

    g_devfs_sb = kalloc(sizeof(superblock_t));
    g_devfs_sb->fs_name             = "DEVFS";
    g_devfs_sb->ops.lookup          = devfs_lookup;
    g_devfs_sb->ops.write           = devfs_write;
    g_devfs_sb->ops.read            = devfs_read;

    g_devfs_sb->root                = &g_devfs_root->inode;

    g_devfs_root->inode.parent_sb   = g_devfs_sb;

    devfs_create_node(g_devfs_root, "null", &null_ops);
    
    return g_devfs_sb;
}