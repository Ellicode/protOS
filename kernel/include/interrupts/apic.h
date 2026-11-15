/**
 * @file        apic.h
 * @brief       APIC header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#pragma once
#include "cpu/acpi.h"

#define CPUID_FEAT_APIC (1ULL << 9U)

typedef struct madt_header_t {
    sdt_header_t    header;
    uint32_t        lapic_address;
    uint32_t        flags;
} __attribute__ ((packed)) madt_header_t;

typedef struct madt_entry_header_t {
    uint8_t type;
    uint8_t length;
} __attribute__ ((packed)) madt_entry_header_t;

typedef struct madt_ioapic_entry_t {
    madt_entry_header_t header;
    uint8_t             id;
    uint8_t             reserved;
    uint32_t            address;
    uint32_t            gsi_base;
} __attribute__ ((packed)) madt_ioapic_entry_t;
typedef struct madt_iso_entry_t {
    madt_entry_header_t header;
    uint8_t     reserved;
    uint8_t     irq;
    uint32_t    gsi;
    uint16_t    flags;
} __attribute__((packed)) madt_iso_entry_t;

enum {
    MADT_ENTRY_LAPIC                = 0,
    MADT_ENTRY_IOAPIC               = 1,
    MADT_ENTRY_IOAPIC_OVERRIDE      = 2,
    MADT_ENTRY_IOAPIC_NMI_SOURCE    = 3,
    MADT_ENTRY_LAPIC_NMI            = 4,
    MADT_ENTRY_LAPIC_OVERRIDE       = 5,
    MADT_ENTRY_x2APIC               = 9,
};

int apic_init();