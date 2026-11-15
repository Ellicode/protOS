/**
 * @file        panic.h
 * @brief       Kernel panic header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include "interrupts/isr.h"

typedef struct stack_frame_t {
    struct stack_frame_t    *next_frame;
    void                    *rip;
} stack_frame_t;

#define MAX_DEPTH 20

extern const char *panic_messages[];

void panic_handler(const char *message, isr_frame_t *frame);
extern void panic(const char *message);