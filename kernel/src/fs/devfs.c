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

devfs_node_t *devfs_create_node(devfs_node_t *parent, char *name, const inode_ops_t *ops) {
    devfs_node_t *node = kalloc(sizeof(devfs_node_t));
    if (node == NULL) { return NULL; }

    node->parent            = parent;
    node->name              = name;
    node->inode.type        = S_IFREG;
    node->inode.size        = 0;
    node->inode.data        = node;
    node->inode.parent_sb   = g_devfs_sb;
    node->inode.id          = ++g_curr_ino;
    node->inode.ops         = ops;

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

const inode_ops_t null_ops = {
    .read = null_read,
    .write = null_write,
};

superblock_t *devfs_init() {
    g_devfs_root = kalloc(sizeof(devfs_node_t));
    if (g_devfs_root == NULL) { return NULL; }
    g_devfs_root->inode.type        = S_IFDIR;
    g_devfs_root->inode.data        = g_devfs_root;
    g_devfs_root->inode.id          = ++g_curr_ino;

    g_devfs_sb = kalloc(sizeof(superblock_t));
    if (g_devfs_sb == NULL) {
        kfree(g_devfs_root);
        return NULL;
    }
    g_devfs_sb->fs_name             = "DEVFS";
    g_devfs_sb->root                = &g_devfs_root->inode;

    inode_ops_t *root_ops = kalloc(sizeof(inode_ops_t));
    if (root_ops == NULL) {
        kfree(g_devfs_root);
        kfree(g_devfs_sb);
        return NULL;
    }
    root_ops->lookup                = devfs_lookup;

    g_devfs_root->inode.ops         = root_ops;
    g_devfs_root->inode.parent_sb   = g_devfs_sb;

    devfs_create_node(g_devfs_root, "null", &null_ops);
    
    return g_devfs_sb;
}