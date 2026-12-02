/**
 * @file        queue.h
 * @brief       Wait queues header file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#pragma once
#include <errno.h>
#include "utils/ticketlock.h"
#include "user/proc.h"
#include "utils/ll.h"
#include "mem/heap.h"

typedef struct wait_queue_t {
    thread_wrapper_t    *head;
    ticketlock_t        lock;
} wait_queue_t;

static inline int wait_queue_sleep(wait_queue_t *queue, thread_t *thread) {
    thread_wrapper_t *wrapper = kalloc(sizeof(thread_wrapper_t));
    if (wrapper == NULL) { return ENOMEM; }

    int irqs = ticketlock_lock(&queue->lock);
    wrapper->thread = thread;
    LL_APPEND(wrapper, queue->head);
    thread->state = THREAD_BLOCKED;
    ticketlock_unlock(&queue->lock, irqs);

    sched_yield();
    return 0;
}

static inline void wait_queue_wake_all(wait_queue_t *queue) {
    int irqs = ticketlock_lock(&queue->lock);
    thread_wrapper_t *wrapper = queue->head;
    while (wrapper != NULL) {
        thread_wrapper_t *next = wrapper->next;
        wrapper->thread->state = THREAD_READY;
        LL_UNLINK(queue->head, wrapper);
        kfree(wrapper);
        wrapper = next;
    }
    ticketlock_unlock(&queue->lock, irqs);
}