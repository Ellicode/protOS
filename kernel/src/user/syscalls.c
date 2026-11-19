/**
 * @file        syscalls.c
 * @brief       System calls source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <errno.h>
#include <stddef.h>
#include <sys/syscall.h>
#include "user/proc.h"
#include "user/syscalls.h"
#include "debug/logger.h"

void *syscall_callbacks[] = {
    [SYS_EXIT]      = sys_exit,

    // TODO: Remove debug syscalls
    [DBG_LOG]   = sys_dbg_log,
};

int64_t syscall_handler(uint64_t num, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    if (num >= SYSCALL_COUNT && num < DBG_START) {
        return ENOSYS;
    }

    syscall_t handler = syscall_callbacks[num];
    if (handler == NULL) { return ENOSYS; }

    return handler(a1, a2, a3, a4, a5, a6);
}

void syscalls_init() {
    // TODO: use the `syscall` instructions
}