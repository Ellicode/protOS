/**
 * @file        ata.c
 * @brief       ATA driver header file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#include <string.h>
#include <stdint.h>
#include "drivers/block/ata.h"
#include "debug/logger.h"
#include "utils/io.h"

static void ata_400ns_delay(uint16_t control) {
    for (int i = 0; i < 4; i++) {
        inb(control);
    }
}

static void ata_select_drive(uint16_t io, char drive) {
    uint16_t control = drive == ATA_DRIVE_MASTER ? ATA_CTRL_MASTER : ATA_CTRL_SLAVE;
    outb(io + ATA_REG_DRIVE, drive == ATA_DRIVE_MASTER ? 0xA0 : 0xB0);
    ata_400ns_delay(control);
}

static int ata_wait_not_busy(uint16_t io) {
    for (int i = 0; i < ATA_TIMEOUT_MAX; i++) {
        uint8_t status = inb(io + ATA_REG_STATUS);
        if (!(status & ATA_STAT_BSY)) {
            return 1;
        }
    }

    return 0;
}

int ata_identify(char bus, char drive) {
    uint16_t io = bus == ATA_BUS_PRIMARY ? ATA_IO_PRIMARY : ATA_IO_SECONDARY;

    if (inb(io + ATA_REG_STATUS) == 0xFF) { return 0; }

    ata_select_drive(io, drive);
    
    outb(io + ATA_REG_SECTOR_COUNT, 0);
    outb(io + ATA_REG_LBA0, 0);
    outb(io + ATA_REG_LBA1, 0);
    outb(io + ATA_REG_LBA2, 0);

    outb(io + ATA_REG_CMD, ATA_CMD_IDENTIFY);
    uint16_t status = inb(io + ATA_REG_STATUS);
    if (status == 0) { return 0; }


    if (!ata_wait_not_busy(io)) {
        return 0; // TIMEOUT
    }

    uint8_t lba1 = inb(io + ATA_REG_LBA1);
    uint8_t lba2 = inb(io + ATA_REG_LBA2);
    if (lba1 != 0 || lba2 != 0) { return 0; } // Non-conventional disk

    for (int i = 0; i < ATA_TIMEOUT_MAX; i++) {
        uint8_t status = inb(io + ATA_REG_STATUS);
        if (status & ATA_STAT_DRQ) {
            break;
        } 
        if (status & ATA_STAT_ERR) {
            return 0;
        }
        if (i == ATA_TIMEOUT_MAX - 1) {
            return 0; // TIMEOUT
        }
    }

    static uint16_t identify_buf[256];    
    for (int i = 0; i < 256; i++) {
        identify_buf[i] = inw(io + ATA_REG_DATA);
    }
    char *raw_identify_buf = (char *)identify_buf;
    char model[41];

    for (int i = 0; i < 40; i += 2) {
        model[i]     = raw_identify_buf[54 + i + 1];
        model[i + 1] = raw_identify_buf[54 + i];
    }
    model[40] = '\0';

    if (identify_buf[83] & (1U << 10U)) {
        kdebug("Drive supports LBA48 mode");
    }

    kdebug("Detected ATA drive \"%s\" (bus=%d, drive=%d)", model, bus, drive);
    return 1;
}