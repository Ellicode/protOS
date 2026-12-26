/**
 * @file        syscall.h
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stdint.h>

// Syscall IDs of the protOS ABI
enum {
    SYS_EXIT,
    SYS_OPEN,
    SYS_CLOSE,
    SYS_READ,
    SYS_WRITE,

    SYSCALL_COUNT,
};

/**
 * Invokes a system call to the protOS kernel
 * 
 * @param num The sysem call ID
 * 
 * The following arguments are via the syscall to the protOS kernel. 
 * Please refer to the official protOS documentation for more info.
 */
uint64_t syscall(uint64_t num, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6);