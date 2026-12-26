/**
 * @file        tty.c
 * @brief       Terminal interface source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <string.h>
#include <errno.h>
#include "debug/logger.h"
#include "ui/console.h"
#include "fs/devfs.h"
#include "fs/vfs.h"
#include "mem/heap.h"
#include "drivers/tty.h"

static int tty_next_id = 0;

static ssize_t tty_write(inode_t *inode, const void *buffer, size_t count, off_t offset) {
    (void)offset;

    if (buffer == NULL) { return -1; }
    devfs_node_t *node = inode->data;
    tty_t *tty = node->data;
    return tty->ops->write(tty, buffer, count);
}

const inode_ops_t tty_ops = {
    .write = tty_write,
};

int tty_create(devfs_node_t *parent, char *name, const tty_ops_t *ops) {
    tty_t *tty = kalloc(sizeof(tty_t));
    if (tty == NULL) { return ENOMEM; }
    
    tty->id = tty_next_id++;
    tty->ops = ops;

    devfs_node_t *node = devfs_create_node(parent, name, &tty_ops);
    if (node == NULL) { return -1; }
    node->data = tty;

    ticketlock_init(&tty->lock);
    return 0;
}

static ssize_t console_write(struct tty_t *tty, const char *buffer, size_t count) {
    if (tty == NULL || buffer == NULL) { return 0; }

    int lock1r = ticketlock_lock(&tty->lock);
    print(buffer);
    ticketlock_unlock(&tty->lock, lock1r);
    
    return (ssize_t)count;
}

const tty_ops_t console_ops = {
    .write = console_write,
};

int tty_init() {
    int ret = tty_create(g_devfs_root, "tty0", &console_ops);
    if (ret != 0) { 
        kerror("Could not create tty device: %s", strerror(ret));
        return 1;
    }
    return 0;
}

// meow meow meow :3