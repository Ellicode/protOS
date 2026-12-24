/**
 * @file        apic.c
 * @brief       APIC source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#include <cpuid.h>
#include <string.h>
#include "debug/logger.h"
#include "cpu/acpi.h"
#include "utils/io.h"
#include "dt/idt.h"
#include "interrupts/apic.h"
#include "interrupts/lapic.h"
#include "interrupts/ioapic.h"
#include "interrupts/pic.h"
#include "drivers/pit.h"
#include "boot.h"
#include "panic.h"
#include "utils/align.h"

static madt_header_t *madt_fetch() {
    rsdp_descriptor_v1_t *rsdp = g_boot_info.rsdp;
    if (rsdp->revision == 2) {
        rsdp_descriptor_v2_t *rsdp_v2 = g_boot_info.rsdp;

        xsdt_header_t *xsdt = (xsdt_header_t *)ALIGN_UP(rsdp_v2->xsdt_address + g_boot_info.hhdm, 8);
        if (!xsdt) {
            kerror("XSDT not found");
            return NULL;
        }

        size_t xsdt_entry_count = (xsdt->header.length - sizeof(sdt_header_t)) / 8;
        for (size_t i = 0; i < xsdt_entry_count; i++) {
            madt_header_t *entry = (madt_header_t *)(xsdt->sdtAddresses[i] + g_boot_info.hhdm);
            if (strncmp(entry->header.signature, "APIC", 4) == 0) {
                return entry;
            }
        }
    } else if (rsdp->revision == 0) {
        rsdt_header_t *rsdt = (rsdt_header_t *)ALIGN_UP(rsdp->rsdt_address + g_boot_info.hhdm, 4);
        if (!rsdt) {
            kerror("RSDT not found");
            return NULL;
        }

        size_t rsdt_entry_count = (rsdt->header.length - sizeof(sdt_header_t)) / 8;
        for (size_t i = 0; i < rsdt_entry_count; i++) {
            madt_header_t *entry = (madt_header_t *)(rsdt->sdtAddresses[i] + g_boot_info.hhdm);
            if (strncmp(entry->header.signature, "APIC", 4) == 0) {
                return entry;
            }
        }
    }
    return NULL;
}

static void madt_parse(madt_header_t *madt) {
    uint8_t *madt_base = (uint8_t *)madt;
    size_t offset = sizeof(madt_header_t);

    while (offset < madt->header.length) {
        madt_entry_header_t *entry_hdr = (madt_entry_header_t *)(madt_base + offset);
        if (entry_hdr->length == 0) { break; }
        kdebug("MADT entry type %d", entry_hdr->type);
        
        switch (entry_hdr->type) {
            case MADT_ENTRY_IOAPIC:
                ioapic_init((madt_ioapic_entry_t *)entry_hdr);
                break;
            case MADT_ENTRY_IOAPIC_OVERRIDE:
                ioapic_parse_iso((madt_iso_entry_t *)entry_hdr);
                break;
            default:
                break;
        }

        offset += entry_hdr->length;
    }    
}

int apic_init() {
    uint32_t unused, edx;
    __get_cpuid(1, &unused, &unused, &unused, &edx);

    if (!(edx & CPUID_FEAT_APIC)) {
        kerror("CPU flag \"APIC\" unsupported");
        pic_init();
        return 1;
    }

    pic_disable();
    kdebug("PIC disabled");

    madt_header_t *madt = madt_fetch();
    if (madt == NULL) {
        kerror("MADT table not present");
        pic_init();
        return 1;
    }

    ioapic_init_overrides();
    madt_parse(madt);
    lapic_init(madt);
    ioapic_fill();

    lapic_timer_init();

    return 0;
}