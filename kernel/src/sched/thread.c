/**
 * @file        thread.c
 * @brief       Scheduler threads source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include "sched/thread.h"
#include "user/proc.h"
#include "utils/ticketlock.h"
#include "utils/ll.h"
#include "mem/heap.h"
#include "mem/vmm.h"
#include "debug/logger.h"
#include "std/string.h"
#include "dt/gdt.h"
#include "boot.h"

thread_t *threads       = NULL;
thread_t *current       = NULL;
int thread_count        = 0;
ticketlock_t threads_lock;

int sched_init() {
    threads = kalloc(sizeof(thread_t));
    if (threads == NULL) { return 1; }

    threads->prev   = threads;
    threads->next   = NULL;
    threads->state  = THREAD_READY;
    threads->stack  = NULL;
    threads->ctx    = NULL;

    current         = threads;
    thread_count    = 1;

    kdebug("Thread stack size: %d bytes (%f kb)", THREAD_STACK_SIZE, THREAD_STACK_SIZE / 1024.0);

    return 0;
}

isr_frame_t *sched_tick(isr_frame_t *ctx) {
    current->ctx = ctx;

    if (current->state == THREAD_RUNNING) {
        current->state = THREAD_READY;
    }

    thread_t *next = current;
    do {
        next = next->next != NULL ? next->next : threads;
    } while (next->state != THREAD_READY && next != current);

    if (next->proc != NULL) {
        if (current->proc == NULL || next->proc->cr3 != current->proc->cr3) {
            g_tss.rsp0 = (uint64_t)next->proc->kstack + KERNEL_STACK_SIZE;
            load_cr3((void *)next->proc->cr3);
        }
    } else {
        if (current->proc != NULL) {
            load_cr3(g_kern_pml4 - g_boot_info.hhdm);
        }
    }

    current = next;
    current->state = THREAD_RUNNING;
    
    return current->ctx;
}

thread_t *uthread_create(uint64_t cr3, void (*rip)()) {
    kdebug("Creating user thread (rip=%x)", rip);

    int lock1r = ticketlock_lock(&threads_lock);

    thread_t *thread = kalloc(sizeof(thread_t));
    if (thread == NULL) {
        goto failure;
    }

    isr_frame_t *ctx = kalloc(sizeof(isr_frame_t));
    if (ctx == NULL) {
        kfree(thread);
        goto failure;
    }

    vmm_map_range((uint64_t *)(cr3 + g_boot_info.hhdm), (void *)USER_STACK_BASE, USER_STACK_SIZE, VMM_USER | VMM_WRITE);

    thread->state       = THREAD_READY;
    thread->stack       = (void *)USER_STACK_BASE;
    thread->ctx         = ctx;
    thread->ctx->rip    = (uint64_t)rip;
    thread->ctx->cs     = (uint64_t)GDT_OFFSET_USER_CODE | 3U;
    thread->ctx->ss     = (uint64_t)GDT_OFFSET_USER_DATA | 3U;
    uintptr_t stack_top = (uintptr_t)USER_STACK_BASE + USER_STACK_SIZE;
    thread->ctx->rsp    = (stack_top & ~(uintptr_t)0xFULL) - 8;
    thread->ctx->rflags = 0x202;

    thread_count++;
    LL_APPEND(thread, threads);

    ticketlock_unlock(&threads_lock, lock1r);
    return thread;

    failure:
    ticketlock_unlock(&threads_lock, lock1r);
    return NULL;
}

thread_t *kthread_create(void (*rip)()) {
    kdebug("Creating user thread (rip=%x)", rip);

    int lock1r = ticketlock_lock(&threads_lock);

    thread_t *thread    = kalloc(sizeof(thread_t));
    if (thread == NULL) {
        goto failure;
    }
    isr_frame_t *ctx    = kalloc(sizeof(isr_frame_t));
    if (ctx == NULL) {
        kfree(thread);
        goto failure;
    }
    void *stack         = kalloc(THREAD_STACK_SIZE); 
    if (stack == NULL) { 
        kfree(thread);
        kfree(ctx);
        goto failure;
    }

    thread->state       = THREAD_READY;
    thread->stack       = stack;
    thread->ctx         = ctx;
    thread->ctx->rip    = (uint64_t)rip;
    thread->ctx->cs     = (uint64_t)GDT_OFFSET_KERNEL_CODE;
    thread->ctx->ss     = (uint64_t)GDT_OFFSET_KERNEL_DATA;
    uintptr_t stack_top = (uintptr_t)stack + THREAD_STACK_SIZE;
    thread->ctx->rsp    = (stack_top & ~(uintptr_t)0xFULL) - 8;
    thread->ctx->rflags = 0x202;

    thread_count++;
    LL_APPEND(thread, threads);

    ticketlock_unlock(&threads_lock, lock1r);
    return thread;

    failure:
    ticketlock_unlock(&threads_lock, lock1r);
    return NULL;
}