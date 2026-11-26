/**
 * @file        fcntl.h
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once

#define O_RDONLY    (1U << 0U)
#define O_WRONLY    (1U << 1U)
#define O_RDWR      (O_RDONLY | O_WRONLY)
#define O_EXEC      (1U << 2U)
#define O_SEARCH    (1U << 3U)

#define O_APPEND    (1U << 4U)
#define O_CLOEXEC   (1U << 5U)
#define O_CREAT     (1U << 6U)
#define O_DIRECTORY (1U << 7U)
#define O_DSYNC     (1U << 8U)
#define O_EXCL      (1U << 9U)
#define O_NOCTTY    (1U << 10U)
#define O_NONBLOCK  (1U << 11U)
#define O_RSYNC     (1U << 12U)
#define O_SYNC      (1U << 13U)
#define O_TRUNC     (1U << 14U)
#define O_TTY_INIT  (1U << 15U)

// TODO: creat

// TODO: fcntl

int open(const char *path, int oflag, ...);

// TODO: openat