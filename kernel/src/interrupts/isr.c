/**
 * @file        isr.c
 * @brief       Interrupt service routine source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include "dt/idt.h"
#include "interrupts/isr.h"
#include "interrupts/lapic.h"
#include "drivers/pit.h"
#include "drivers/serial.h"
#include "drivers/block/ata/ata.h"
#include "debug/logger.h"
#include "user/syscall.h"
#include "sched/thread.h"
#include "panic.h"

isr_frame_t *isr_handler(isr_frame_t *frame) {
    uint64_t vec = frame->vector;
    isr_frame_t *next = frame;
    switch (vec) {
        case IRQ_LAPIC_TIMER:
            g_lapic_timer_ticks++;
            next = sched_tick(frame);
            break;

        case IRQ_PIT_TIMER:
            g_pit_ticks++;
            break;

        case IRQ_COM1:
            serial_irq_handler();
            break;

        case IRQ_IDT_ENTRY:
            frame->rax = syscall_handler(frame->rax, frame->rdi, frame->rsi, frame->rdx, frame->rcx, frame->r8, frame->r9);
            break;

        case IRQ_ATA_PRIMARY:
            ata_handle_irq(ATA_CHANNEL_PRIMARY);
            break;

        case IRQ_ATA_SECONDARY:
            ata_handle_irq(ATA_CHANNEL_SECONDARY);
            break;

        default:
            if (vec < EXCEPTION_COUNT) {
                panic_handler(panic_messages[vec], frame);
            } else {
                kdebug("Uncaught interrupt recieved (vec: %d)", frame->vector);
            }
            break;
    }

    if (vec >= EXCEPTION_COUNT && vec <= EXCEPTION_COUNT + IRQ_COUNT) {
        lapic_eoi();
    }

    return next;
}