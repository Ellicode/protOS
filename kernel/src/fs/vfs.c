/**
 * @file        vfs.c
 * @brief       Virtual filesystem source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include "mem/heap.h"
#include "fs/vfs.h"
#include "fs/tarfs.h"
#include "fs/devfs.h"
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
        if (current->child_sb != NULL) { current = current->child_sb->root; }

        component = next;
    }

    kfree(temp_path);
    return current;
}

int kopen(inode_t *parent, const char *path, uint16_t oflag, file_descriptor_t **fd) {
    inode_t *inode = vfs_resolve_path(parent, path);
    if (inode == NULL) { return ENOENT; }

    *fd = kalloc(sizeof(file_descriptor_t));
    if (*fd == NULL) { return ENOMEM; }

    (*fd)->flags    = oflag;
    (*fd)->inode    = inode;
    (*fd)->off      = 0;

    return 0;
}

ssize_t kread(file_descriptor_t *fd, void *buffer, size_t count) {
    if (!fd->inode->parent_sb) {
        kwarn("Inode %d does not have a parent superblock", fd->inode->id);
        return -1; // TODO: Use actuall error codes
    }
    if (!fd->inode->parent_sb->ops.read) {
        kwarn("Filesystem \"%s\" does not support READ", fd->inode->parent_sb->fs_name);
        return -1;
    }
    if (!(fd->flags & O_RDONLY)) {
        kwarn("Missing O_RDONLY flag", fd->inode->parent_sb->fs_name);
        return -1;
    }

    ssize_t ret = fd->inode->parent_sb->ops.read(fd, buffer, count);
    fd->off += (off_t)ret;

    return ret;
}


ssize_t kwrite(file_descriptor_t *fd, const void *buffer, size_t count) {
    if (!fd->inode->parent_sb) {
        kwarn("Inode %d does not have a parent superblock", fd->inode->id);
        return -1;
    }
    if (!fd->inode->parent_sb->ops.write) {
        kwarn("Filesystem \"%s\" does not support WRITE", fd->inode->parent_sb->fs_name);
        return -1;
    }
    if (!(fd->flags & O_WRONLY)) {
        kwarn("Missing O_WRONLY flag", fd->inode->parent_sb->fs_name);
        return -1;
    }

    ssize_t ret = fd->inode->parent_sb->ops.write(fd, buffer, count);
    fd->off += (off_t)ret;

    return ret;
}

void vfs_mount(superblock_t *sb, const char *path) {
    if (sb == NULL || path == NULL) { return; }
    if (strcmp(path, "/") != 0) {
        inode_t *mp = vfs_resolve_path(g_rootfs->root, path);
        if (mp == NULL) { 
            kerror("Could not mount FS: %s", strerror(ENOENT));
            return;
        }
        mp->child_sb = sb;
    } else {
        g_rootfs = sb;
    }
    ksuccess("Mounted \"%s\" filesystem at \"%s\".", sb->fs_name, path);
}

int vfs_init() {
    superblock_t *tarfs = tarfs_init();
    vfs_mount(tarfs, "/");

    superblock_t *devfs = devfs_init();
    vfs_mount(devfs, "/dev/");

    return 0;
}