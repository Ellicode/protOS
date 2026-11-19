/**
 * @file        syscall.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stdint.h>
#include "sys/syscall.h"

uint64_t syscall(uint64_t num, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6) {
    uint64_t ret;

    register uint64_t r8 __asm__("r8") = a5;
    register uint64_t r9 __asm__("r9") = a6;

    __asm__ volatile (
        "int $0x80"
        : "=a"(ret)
        : "a"(num),
          "D"(a1),
          "S"(a2),
          "d"(a3),
          "c"(a4),
          "r"(r8),
          "r"(r9)
        : "memory"
    );
    
    return ret;
}