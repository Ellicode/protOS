/**
 * @file        vfs.c
 * @brief       Virtual filesystem source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <errno.h>
#include <string.h>
#include "mem/heap.h"
#include "fs/vfs.h"
#include "fs/tarfs.h"
#include "debug/logger.h"
#include "std/string.h"

ino_t g_curr_ino = 0;
superblock_t *g_rootfs = NULL;

static inode_t *vfs_lookup(inode_t *parent, const char *path) {
    if (!parent->parent_sb) {
        kwarn("Fnode %d does not have a parent superblock", parent->id);
        return NULL;
    }
    if (!parent->parent_sb->ops.lookup) {
        kwarn("Filesystem \"%s\" does not support LOOKUP", parent->parent_sb->fs_name);
        return NULL;
    }

    inode_t *out;
    int res = parent->parent_sb->ops.lookup(parent, path, &out);

    if (res != 0) { return NULL; }

    return out;
}

static inode_t *vfs_resolve_path(inode_t *parent, const char *path) {
    if (parent == NULL) {
        parent = g_rootfs->root;
    }

    inode_t *current = parent;
    if (path[0] == PATH_DELIM) {
        if (strlen(path) == 1) { 
            return g_rootfs->root; 
        }
        current = g_rootfs->root;
    }

    char *saveptr = NULL;
    char *temp_path = strdup(path);
    char *component = strtok_r(temp_path, "/", &saveptr);

    while (component) {
        if (component[0] == '\0' || strcmp(component, ".") == 0) {
            component = strtok_r(NULL, "/", &saveptr);
            continue;
        }

        char *next = strtok_r(NULL, "/", &saveptr);
        current = vfs_lookup(current, component);
        if (current == NULL) { break; }

        component = next;
    }

    kfree(temp_path);
    return current;
}

int kopen(inode_t *parent, const char *path, char *mode, file_descriptor_t **fd) {
    *fd = kalloc(sizeof(file_descriptor_t));
    if (*fd == NULL) { return ENOMEM; }

    inode_t *inode = vfs_resolve_path(parent, path);
    if (inode == NULL) { return ENOENT; }

    (*fd)->inode   = inode;
    (*fd)->off     = 0;

    return 0;
}

size_t kread(file_descriptor_t *fd, void *buffer, size_t count) {
    if (!fd->inode->parent_sb) {
        kwarn("Inode %d does not have a parent superblock", fd->inode->id);
        return -1;
    }
    if (!fd->inode->parent_sb->ops.read) {
        kwarn("Filesystem \"%s\" does not support READ", fd->inode->parent_sb->fs_name);
        return -1; // EPERM
    }

    size_t ret = fd->inode->parent_sb->ops.read(fd, buffer, count);
    fd->off += (off_t)ret;

    return ret;
}

int vfs_init() {
    g_rootfs = tarfs_init();
    if (g_rootfs == NULL) { return 1; }
    
    ksuccess("Mounted \"%s\" filesystem at \"%s\".", g_rootfs->fs_name, "/");

    return 0;
}