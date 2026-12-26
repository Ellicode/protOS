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
#include "fs/extfs.h"
#include "debug/logger.h"
#include "std/string.h"
#include "utils/ll.h"
#include "mem/pmm.h"

superblock_t *g_rootfs = NULL;
mount_t *g_mounts = NULL;
inode_t *g_kernel_inodes[INODES_MAX];

static inode_t *vfs_acquire_inode(inode_t *inode) {
    if (inode == NULL) { return NULL; }
    inode->ref_count++;
    return inode;
}

static void vfs_release_inode(inode_t *inode) {
    if (inode == NULL) { return; }
    if (--inode->ref_count == 0) {
        for (int i = 0; i < INODES_MAX; i++) {
            inode_t *open_inode = g_kernel_inodes[i];
            if (open_inode != NULL && open_inode->parent_sb == inode->parent_sb && open_inode->id == inode->id) {
                g_kernel_inodes[i] = NULL;
                break;
            }
        }

        if (inode->ops != NULL && inode->ops->destroy != NULL) {
            inode->ops->destroy(inode);
        }

        kfree(inode);
    }
}

static inode_t *vfs_get_or_create_inode(inode_t *inode) {
    if (inode == NULL) { return NULL; }

    for (int i = 0; i < INODES_MAX; i++) {
        inode_t *open_inode = g_kernel_inodes[i];
        if (open_inode != NULL && open_inode->parent_sb == inode->parent_sb && open_inode->id == inode->id) {
            return vfs_acquire_inode(open_inode);
        }
    }

    inode_t *new_inode = kalloc(sizeof(inode_t));
    if (new_inode == NULL) { return NULL; }

    memcpy(new_inode, inode, sizeof(inode_t));

    new_inode->ref_count = 1;

    for (int i = 0; i < INODES_MAX; i++) {
        if (g_kernel_inodes[i] == NULL) {
            g_kernel_inodes[i] = new_inode;
            break;
        }
    }

    return vfs_acquire_inode(new_inode);
}

static inode_t *vfs_lookup(inode_t *parent, const char *path) {
    if (parent == NULL || path == NULL) { return NULL; }

    if (!parent->ops || !parent->ops->lookup) {
        kwarn("Filesystem \"%s\" does not support LOOKUP", parent->parent_sb->fs_name);
        return NULL;
    }

    inode_t tmp = { 0 };
    int res = parent->ops->lookup(parent, path, &tmp);
    if (res != 0) { return NULL; }

    return vfs_get_or_create_inode(&tmp);
}

static inode_t *vfs_resolve_path(inode_t *parent, const char *path) {
    if (!path || !g_rootfs || !g_rootfs->root) {
        return NULL;
    }

    inode_t *parent_dir = (parent ? parent : g_rootfs->root);
    inode_t *current = vfs_acquire_inode(path[0] == PATH_DELIM ? g_rootfs->root : parent_dir);

    char *temp_path = strdup(path);

    if (!temp_path) {
        vfs_release_inode(current);
        return NULL;
    }

    char *saveptr = NULL;
    char *component = strtok_r(temp_path, "/", &saveptr);

    while (component) {
        if (strcmp(component, ".") == 0) {
            component = strtok_r(NULL, "/", &saveptr);
            continue;
        }

        inode_t *next = vfs_lookup(current, component);

        if (next == NULL) {
            vfs_release_inode(current);
            current = NULL;
            break;
        }

        vfs_release_inode(current);
        current = next;
        
        if (current->child_sb != NULL) {
            inode_t *mounted_root = vfs_acquire_inode(current->child_sb->root);
            vfs_release_inode(current);
            current = mounted_root;
        }

        component = strtok_r(NULL, "/", &saveptr);
    }

    kfree(temp_path);
    return current;
}

int kopen(inode_t *parent, const char *path, uint16_t oflag, file_descriptor_t **fd) {
    inode_t *inode = vfs_resolve_path(parent, path);
    if (inode == NULL) { 
        vfs_release_inode(inode);
        return ENOENT;
    }

    *fd = kalloc(sizeof(file_descriptor_t));
    if (*fd == NULL) {
        vfs_release_inode(inode);
        return ENOMEM;
    }

    (*fd)->flags    = oflag;
    (*fd)->inode    = inode;
    (*fd)->off      = 0;

    return 0;
}

int kclose(file_descriptor_t *fd) {
    if (fd == NULL) { return EINVAL; }

    vfs_release_inode(fd->inode);
    kfree(fd);

    return 0;
}

ssize_t kread(file_descriptor_t *fd, void *buffer, size_t count) {
    if (buffer == NULL) {
        kwarn("Invalid buffer");
        return -EINVAL;
    }
    if (fd == NULL || fd->inode == NULL) {
        kwarn("Invalid file descriptor");
        return -EINVAL;
    }
    if (fd->inode->ops == NULL || fd->inode->ops->read == NULL) {
        kwarn("Filesystem \"%s\" does not support READ", fd->inode->parent_sb->fs_name);
        return -EIO;
    }
    if (!(fd->flags & O_RDONLY)) {
        kwarn("Missing O_RDONLY flag", fd->inode->parent_sb->fs_name);
        return -EACCES;
    }

    ssize_t ret = fd->inode->ops->read(fd->inode, buffer, count, fd->off);
    fd->off += (off_t)ret;

    return ret;
}


ssize_t kwrite(file_descriptor_t *fd, const void *buffer, size_t count) {
    if (buffer == NULL) {
        kwarn("Invalid buffer");
        return -EINVAL;
    }
    if (fd == NULL || fd->inode == NULL) {
        kwarn("Invalid file descriptor");
        return -EINVAL;
    }
    if (fd->inode->ops == NULL || fd->inode->ops->write == NULL) {
        kwarn("Filesystem \"%s\" does not support WRITE", fd->inode->parent_sb->fs_name);
        return -EIO;
    }
    if (!(fd->flags & O_WRONLY)) {
        kwarn("Missing O_WRONLY flag", fd->inode->parent_sb->fs_name);
        return -EACCES;
    }

    ssize_t ret = fd->inode->ops->write(fd->inode, buffer, count, fd->off);
    fd->off += (off_t)ret;

    return ret;
}

int vfs_mount(superblock_t *sb, const char *path) {
    if (sb == NULL || path == NULL) { return EINVAL; }
    if (strcmp(path, "/") != 0) {
        inode_t *mp = vfs_resolve_path(g_rootfs->root, path);
        if (mp == NULL) { 
            vfs_release_inode(mp);
            return ENOENT;
        }
        if (mp->type != S_IFDIR) {
            vfs_release_inode(mp);
            return ENOTDIR;
        }

        mp->child_sb = sb;
        
        mount_t *mount = kalloc(sizeof(mount_t));
        if (mount == NULL) {
            vfs_release_inode(mp);
            kfree(mp);
            return ENOMEM;
        }
        mount->child_sb = sb;
        mount->mount_point = mp->id;
        mount->parent_sb = mp->parent_sb;

        LL_APPEND(mount, g_mounts);
    } else {
        g_rootfs = sb;
    }
    ksuccess("Mounted \"%s\" filesystem at \"%s\".", sb->fs_name, path);
    return 0;
}

int vfs_init() {
    int err = 0;

    // superblock_t *tarfs = tarfs_init();
    // if (tarfs == NULL) {
    //     kerror("Could not mount tarfs.");
    //     return ENODEV;
    // }
    // err = vfs_mount(tarfs, "/");
    // if (err != 0) {
    //     kerror("Could not mount tarfs: %s", strerror(err));
    //     return err;
    // }

    superblock_t *rootfs = extfs_init(g_root_partition);
    if (rootfs == NULL) {
        kerror("Could not mount root filesystem.");
        return ENODEV;
    }
    err = vfs_mount(rootfs, "/");
    if (err != 0) {
        kerror("Could not mount root filesystem: %s", strerror(err));
        return err;
    }

    superblock_t *devfs = devfs_init();
    if (devfs == NULL) {
        kerror("Could not mount devfs.");
        return ENODEV;
    }
    err = vfs_mount(devfs, "/dev/");
    if (err != 0) {
        kerror("Could not mount devfs: %s", strerror(err));
        return err;
    }

    return 0;
}