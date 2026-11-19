/**
 * @file        boot.c
 * @brief       Main boot sequence source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include "bootloader/limine/preboot.h"
#include "boot.h"
#include "ui/console.h"
#include "debug/logger.h"
#include "dt/gdt.h"
#include "dt/idt.h"
#include "drivers/serial.h"
#include "cpu/sse.h"
#include "user/proc.h"
#include "mem/freelist.h"
#include "mem/vmm.h"
#include "mem/pmm.h"
#include "mem/heap.h"
#include "interrupts/apic.h"
#include "utils/msr.h"
#include "fs/vfs.h"
#include "sched/thread.h"
#include "user/elf.h"
#include "debug/symbols.h"

boot_info_t g_boot_info = (boot_info_t) { .is_defined = 0 };

void kboot() {
    limine_preboot();

    // Check if we actually defined our pre-boot structure with a known booting convention.
    if (g_boot_info.is_defined == 0) { 
        return;
    }

    disable_interrupts();

    msr_check();
    serial_init();

    kinfo("Boot protocol: \"%s\"", g_boot_info.protocol);
    kinfo("Framebuffer information: (width=%d, height=%d, bpp=%d)", 
        g_boot_info.framebuffer.width, 
        g_boot_info.framebuffer.height, 
        g_boot_info.framebuffer.bpp
    );

    INIT(fpu_sse_init, "FPU/SSE");
    INIT(symbols_init, "Symbols");
    INIT(gdt_init, "GDT");
    INIT(idt_init, "IDT");
    INIT(fpmm_init, "PMM (Freelist)");
    INIT(vmm_init, "VMM");
    INIT(heap_init, "Heap");
    INIT(fbcon_init, "Framebuffer console");

    hide_cursor();
    kdebug("\e[40m   \e[41m   \e[42m   \e[43m   \e[44m   \e[45m   \e[46m   \e[47m   \e[0m");
    kdebug("\e[100m   \e[101m   \e[102m   \e[103m   \e[104m   \e[105m   \e[106m   \e[107m   \e[0m");

    INIT(sched_init, "Scheduler");
    INIT(apic_init, "APIC");
    INIT(vfs_init, "VFS");

    kinfo("Welcome to \e[36mProtOS\e[37m! Enjoy your stay :3");

    enable_interrupts();
    spawn("/bin/test");

    while (1) {
        __asm__("hlt");
    }
}