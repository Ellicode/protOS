/**
 * @file        thread.c
 * @brief       Scheduler g_threads source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include <string.h>
#include "sched/thread.h"
#include "user/proc.h"
#include "utils/ticketlock.h"
#include "utils/ll.h"
#include "mem/heap.h"
#include "mem/vmm.h"
#include "debug/logger.h"
#include "dt/gdt.h"
#include "boot.h"
#include "utils/strsize.h"

thread_t *g_threads     = NULL;
thread_t *g_curr_thread = NULL;
int thread_count        = 0;
ticketlock_t threads_lock;

int sched_init() {
    g_threads = kalloc(sizeof(thread_t));
    if (g_threads == NULL) { return 1; }

    g_threads->prev     = g_threads;
    g_threads->next     = NULL;
    g_threads->state    = THREAD_READY;
    g_threads->stack    = NULL;
    g_threads->ctx      = NULL;

    g_curr_thread       = g_threads;
    thread_count        = 1;

    ticketlock_init(&threads_lock);

    kdebug("Thread stack size: %d bytes (%s)", THREAD_STACK_SIZE, strsize(THREAD_STACK_SIZE));

    return 0;
}

void thread_destroy(thread_t *thread) {
    LL_UNLINK(thread, g_threads);
    if (thread->proc != NULL) {
        process_t *proc = thread->proc;
        proc->thread_count--;
        if (proc->thread_count == 0) {
            proc_destroy(proc);
        }
    } else {
        kfree(thread->stack);
    }
    if (thread->ctx_owned) { kfree(thread->ctx); }
    kfree(thread);

    thread_count--;
    if (thread_count == 1) {
        kinfo("No user threads remaining. ProtOS will now halt.");
    }
}

isr_frame_t *sched_tick(isr_frame_t *ctx) {
    if (g_curr_thread == NULL) { return ctx; }
    
    if (g_curr_thread->ctx_owned) {
        kfree(g_curr_thread->ctx);
        g_curr_thread->ctx_owned = 0;
    }
    g_curr_thread->ctx = ctx;

    if (g_curr_thread->state == THREAD_RUNNING) {
        g_curr_thread->state = THREAD_READY;
    }

    thread_t *t = g_threads;
    while (t != NULL) {
        thread_t *t_next = t->next;
        if (t->state == THREAD_TERMINATED && t != g_curr_thread) {
            thread_destroy(t);
        }
        t = t_next;
    }

    thread_t *next = g_curr_thread;
    do {
        next = next->next != NULL ? next->next : g_threads;
    } while (next->state != THREAD_READY && next != g_curr_thread);

    if (next->proc != NULL) {
        if (g_curr_thread->proc == NULL || next->proc->cr3 != g_curr_thread->proc->cr3) {
            g_tss.rsp0 = (uint64_t)next->proc->kstack + KERNEL_STACK_SIZE;
            load_cr3((void *)next->proc->cr3);
        }
    } else {
        if (g_curr_thread->proc != NULL) {
            load_cr3((void *)((uintptr_t)g_kern_pml4 - g_boot_info.hhdm));
        }
    }

    g_curr_thread = next;
    g_curr_thread->state = THREAD_RUNNING;
    
    return g_curr_thread->ctx;
}

thread_t *uthread_create(process_t *proc, void (*rip)()) {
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

    vmm_map_range((uint64_t *)(proc->cr3 + g_boot_info.hhdm), (void *)USER_STACK_BASE, USER_STACK_SIZE, VMM_USER | VMM_WRITE);

    thread->state       = THREAD_READY;
    thread->stack       = (void *)USER_STACK_BASE;
    thread->ctx         = ctx;
    thread->ctx_owned   = 1;
    thread->ctx->rip    = (uint64_t)rip;
    thread->ctx->cs     = (uint64_t)GDT_OFFSET_USER_CODE | 3U;
    thread->ctx->ss     = (uint64_t)GDT_OFFSET_USER_DATA | 3U;
    uintptr_t stack_top = (uintptr_t)USER_STACK_BASE + USER_STACK_SIZE;
    thread->ctx->rsp    = (stack_top & ~(uintptr_t)0xFULL) - 8;
    thread->ctx->rflags = 0x202;
    thread->proc        = proc;

    thread_count++;
    proc->thread_count++;
    LL_APPEND(thread, g_threads);

    ticketlock_unlock(&threads_lock, lock1r);
    return thread;

    failure:
    ticketlock_unlock(&threads_lock, lock1r);
    return NULL;
}

thread_t *kthread_create(void (*rip)(uint64_t), uint64_t arg) {
    kdebug("Creating kernel thread (rip=%x)", rip);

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
    void *stack = kalloc(THREAD_STACK_SIZE); 
    if (stack == NULL) { 
        kfree(thread);
        kfree(ctx);
        goto failure;
    }

    thread->state       = THREAD_READY;
    thread->stack       = stack;
    thread->ctx         = ctx;
    thread->ctx_owned   = 1;
    thread->ctx->rip    = (uint64_t)rip;
    thread->ctx->rdi    = arg;
    thread->ctx->cs     = (uint64_t)GDT_OFFSET_KERNEL_CODE;
    thread->ctx->ss     = (uint64_t)GDT_OFFSET_KERNEL_DATA;
    uintptr_t stack_top = (uintptr_t)stack + THREAD_STACK_SIZE;
    thread->ctx->rsp    = (stack_top & ~(uintptr_t)0xFULL) - 8;
    thread->ctx->rflags = 0x202;

    thread_count++;
    LL_APPEND(thread, g_threads);

    ticketlock_unlock(&threads_lock, lock1r);
    return thread;

    failure:
    ticketlock_unlock(&threads_lock, lock1r);
    return NULL;
}

void thread_stop(thread_t *thread) {
    thread->state = THREAD_TERMINATED;
}