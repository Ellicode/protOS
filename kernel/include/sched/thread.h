/**
 * @file        thread.h
 * @brief       Scheduler threads header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <sys/types.h>
#include "interrupts/isr.h"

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
    char            ctx_owned;
    void            *stack;
    char            state;
    process_t       *proc;

    struct thread_t *prev;
    struct thread_t *next;
} thread_t;

extern thread_t *g_threads;
extern thread_t *g_curr_thread;

extern void sched_yield();

int sched_init();
isr_frame_t *sched_tick(isr_frame_t *ctx);
thread_t *kthread_create(void (*rip)(uint64_t), uint64_t arg);
thread_t *uthread_create(process_t *proc, void (*rip)());
void thread_stop(thread_t *thread);
