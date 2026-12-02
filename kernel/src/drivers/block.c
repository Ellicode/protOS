/**
 * @file        block.c
 * @brief       Block device source file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#include "drivers/block.h"
#include "drivers/block/ata/ata.h"
#include "debug/logger.h"
#include "boot/cmdline.h"
#include "utils/strsize.h"

block_device_t *g_block_devices = NULL;

char *drive_names[] = {
    [DRIVE_ATA] = "ATA",
};

int block_init() {
    char root_guid[37];
    cmdline_get("root", root_guid, 37);
    kdebug("Root partition GUID: %s", root_guid);

    ata_init();

    block_device_t *block_device = g_block_devices;
    while (block_device != NULL) {
        kdebug("%s drive \"%s\" (capacity: %s)", 
            drive_names[block_device->type],
            block_device->name,
            strsize(block_device->block_count * block_device->block_size)
        );
        block_device = block_device->next;
    }
    

    return 0;
}