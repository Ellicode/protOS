/**
 * @file        syscalls.c
 * @brief       System calls source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include "user/syscalls.h"
#include "debug/logger.h"

uint64_t syscall_handler(uint64_t arg1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6) {
    kdebug("syscall! (%d, %d, %d, %d, %d, %d)", arg1, arg2, arg3, arg4, arg5, arg6);
    return 0;
}

void syscalls_init() {
    // TODO: use the `syscall` instructions
}