/**
 * @file        syscall.h
 * @brief       System calls source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stdint.h>
#include <stddef.h>
#include "user/proc.h"

#define MSR_EFER    0xC0000080
#define MSR_STAR    0xC0000081
#define MSR_LSTAR   0xC0000082
#define MSR_FMASK   0xC0000084

#define EFER_SCE    (1ULL << 0ULL)
#define RFLAGS_IF   (1ULL << 9ULL)

static inline int user_ptr_validate(const void *ptr, size_t len) {
    return ptr != NULL && ((ptr + len) <= (void *)USER_SPACE_MAX);
}

typedef int64_t (*syscall_t)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);

void sys_exit(int status);
int sys_open(const char *path, int oflag);
int sys_close(int fd);
ssize_t sys_write(int fd, const void *buffer, size_t count);
ssize_t sys_read(int fd, void *buffer, size_t count);

int64_t syscall_handler(uint64_t num, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6);
