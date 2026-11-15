/**
 * @file        thread.h
 * @brief       Scheduler threads header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include "interrupts/isr.h"
#include "types.h"

typedef struct process_t process_t;

#define THREAD_STACK_SIZE 0x10000

enum {
    THREAD_READY,
    THREAD_RUNNING,
    THREAD_BLOCKED,
    THREAD_TERMINATED,
};

typedef struct thread_t {
    isr_frame_t     *ctx;
    void            *stack;
    char            state;
    process_t       *proc;

    struct thread_t *prev;
    struct thread_t *next;
} thread_t;

int sched_init();
isr_frame_t *sched_tick(isr_frame_t *ctx);
thread_t *kthread_create(void (*rip)());
thread_t *uthread_create(uint64_t cr3, void (*rip)());