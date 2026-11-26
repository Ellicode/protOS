/**
 * @file        tty.h
 * @brief       Terminal interface header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stddef.h>
#include <sys/types.h>
#include "utils/ticketlock.h"

typedef struct tty_t tty_t;

typedef struct tty_ops_t {
    ssize_t (*write)(tty_t *tty, const char *buffer, size_t count);
    ssize_t (*read)(tty_t *tty, char *buffer, size_t count);
} tty_ops_t;

typedef struct tty_t {
    id_t            id;

    const tty_ops_t *ops;
    ticketlock_t    lock;
} tty_t;

int tty_init();