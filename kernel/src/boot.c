/**
 * @file        boot.c
 * @brief       Main boot sequence source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include "boot/limine/preboot.h"
#include "boot.h"
#include "ui/console.h"
#include "debug/logger.h"
#include "debug/symbols.h"
#include "dt/gdt.h"
#include "dt/idt.h"
#include "drivers/serial.h"
#include "block/part.h"
#include "drivers/tty.h"
#include "cpu/sse.h"
#include "user/proc.h"
#include "mem/freelist.h"
#include "mem/vmm.h"
#include "mem/heap.h"
#include "interrupts/apic.h"
#include "fs/vfs.h"
#include "sched/thread.h"
#include "boot/cmdline.h"

boot_info_t g_boot_info = (boot_info_t) { .is_defined = 0 };

void kboot() {
    serial_init();
    limine_preboot();

    // Check if we actually defined our pre-boot structure with a known booting convention.
    if (g_boot_info.is_defined == 0) { 
        kerror("No boot structure detected!");
        return;
    }

    disable_interrupts();

    cmdline_init();

    kinfo("Boot protocol: \"%s\"", g_boot_info.protocol);

    INIT(fpu_sse_init, "FPU/SSE");
    INIT(symbols_init, "Symbols");
    INIT(gdt_init, "GDT");
    INIT(idt_init, "IDT");
    INIT(fpmm_init, "PMM (Freelist)");
    INIT(vmm_init, "VMM");
    INIT(apic_init, "APIC");

    enable_interrupts();

    INIT(heap_init, "Heap");
    INIT(fbcon_init, "Framebuffer console");
    INIT(sched_init, "Scheduler");
    INIT(part_init, "Partition");
    INIT(vfs_init, "VFS");
    INIT(tty_init, "TTY");
    
    kinfo("Welcome to \e[1;96mProtOS\e[0m! Enjoy your stay :3");
    double boot_time_ms = ((double)g_lapic_timer_ticks / (double)LAPIC_TIMER_HZ) * 1000.0;
    kdebug("Booted in %.2fms. Still faster than windows!", boot_time_ms);
    
    show_cursor();

    char *argv[] = { "meow", "mrrp", "maow", "mraow", "nyaa" };
    char *envp[] = { "awawa" };
    spawn("/bin/test", argv, envp);

    while (1) {
        __asm__("hlt");
    }
}