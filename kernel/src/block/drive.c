/**
 * @file        drive.c
 * @brief       Hard drive management source file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#include "block/drive.h"
#include "block/gpt.h"
#include "drivers/block/ata/ata.h"
#include "debug/logger.h"
#include "boot/cmdline.h"
#include "utils/strsize.h"
#include "boot.h"

block_device_t *g_block_devices = NULL;
partition_t *g_root_partition   = NULL;

int drive_init() {
    INIT(ata_init, "ATA");

    // Run once every driver is initialized
    block_device_t *dev = g_block_devices;
    while (dev != NULL) {
        kdebug("Found block device \"%s\" (%d blocks @ %dB = %s)", dev->name, dev->block_count, dev->block_size, strsize(dev->block_count * dev->block_size));
       
        gpt_read(dev);
        
        dev = dev->next;
    }
    

    return 0;
}