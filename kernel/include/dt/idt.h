/**
 * @file        idt.h
 * @brief       Interrupt Descriptor Table header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stdint.h>

#define EXCEPTION_COUNT 32
#define IRQ_COUNT       16

enum {
    EXC_DIVISION_ERROR          = 0U,
    EXC_DEBUG                   = 1U,
    EXC_NMI                     = 2U,
    EXC_BREAKPOINT              = 3U,
    EXC_OVERFLOW                = 4U,
    EXC_BOUND                   = 5U,
    EXC_INVALID_OPCODE          = 6U,
    EXC_DEVICE_UNAVAILABLE      = 7U,
    EXC_DOUBLE_FAULT            = 8U,
    EXC_INVALID_TSS             = 10U,
    EXC_GP_FAULT                = 13U,
    EXC_PAGE_FAULT              = 14U,
    EXC_X87_FLOATING_POINT      = 16U,
    EXC_SIMD_FLOATING_POINT     = 19U,
};

enum {
    IRQ_LAPIC_TIMER             = 32U,
    IRQ_PIT_TIMER               = 33U,
    IRQ_COM1                    = 37U,
    IRQ_IDT_ENTRY               = 0x80U,
};

typedef struct idt_entry_t {
	uint16_t    isr_low;
	uint16_t    kernel_cs;
	uint8_t	    ist;
	uint8_t     attributes;
	uint16_t    isr_mid;
	uint32_t    isr_high;
	uint32_t    reserved;
} __attribute__((packed)) idt_entry_t;

extern void isr_call_0();   // Division error
extern void isr_call_1();   // Debug exception
extern void isr_call_2();   // Non maskable interrupt
extern void isr_call_3();   // Breakpoint exception
extern void isr_call_4();   // Overflow exeption
extern void isr_call_5();   // Bound exception
extern void isr_call_6();   // Invalid opcode
extern void isr_call_7();   // Device unavailable
extern void isr_call_8();   // Double fault
extern void isr_call_10();  // Invalid TSS
extern void isr_call_13();  // General Protection fault (i hate you)
extern void isr_call_14();  // Page fault
extern void isr_call_16();  // x87 floating point error
extern void isr_call_19();  // SIMD floating point error

extern void isr_call_32();  // APIC timer
extern void isr_call_33();  // PIT calibration
extern void isr_call_37();  // COM1

extern void isr_call_128();  // System call

int idt_init();

int interrupts_enabled();
void enable_interrupts();
void disable_interrupts();
void restore_interrupts(int irqs);