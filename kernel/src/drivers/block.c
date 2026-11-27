/**
 * @file        block.c
 * @brief       Block device source file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#include "drivers/block/ata.h"
#include "debug/logger.h"
#include "boot/cmdline.h"

int block_init() {
    char root_guid[37];
    cmdline_get("root", root_guid, 37);
    kdebug("Root partition GUID: %s", root_guid);

    ata_identify(ATA_BUS_PRIMARY, ATA_DRIVE_MASTER);
    ata_identify(ATA_BUS_PRIMARY, ATA_DRIVE_SLAVE);
    ata_identify(ATA_BUS_SECONDARY, ATA_DRIVE_MASTER);
    ata_identify(ATA_BUS_SECONDARY, ATA_DRIVE_SLAVE);

    return 0;
}