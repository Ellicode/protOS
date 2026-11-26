/**
 * @file        devfs.h
 * @brief       Virtual device filesystem header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include "fs/vfs.h"

typedef struct devfs_node_t {
    char                *name;

    inode_t             inode;
    const file_ops_t    *ops;
    void                *data;

    struct devfs_node_t *parent;
    struct devfs_node_t *child;
    struct devfs_node_t *next;
} devfs_node_t;

extern superblock_t *g_devfs_sb;
extern devfs_node_t *g_devfs_root;

superblock_t *devfs_init();

devfs_node_t *devfs_create_node(devfs_node_t *parent, char *name, const file_ops_t *ops);