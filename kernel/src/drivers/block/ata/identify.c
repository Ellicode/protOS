/**
 * @file        identify.c
 * @brief       ATA identify source file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#include <string.h>
#include "debug/logger.h"
#include "drivers/block/ata/ata.h"
#include "block/part.h"
#include "utils/io.h"
#include "utils/ll.h"

static void ata_parse_model(uint16_t *identify_buf, char *model) {
    if (identify_buf == NULL || model == NULL) { return; }
    char *raw_identify_buf = (char *)identify_buf;

    // Swap pairs of 2 chars
    for (int i = 0; i < 40; i += 2) {
        model[i] = raw_identify_buf[54 + i + 1];
        model[i + 1] = raw_identify_buf[54 + i];
    }
    model[40] = '\0';

    for (int i = 39; i >= 0; i--) {
        if (model[i] != ' ') { break; }
        model[i] = '\0';
    }
}

static int ata_register_drive(unsigned char channel, unsigned char drive, uint16_t *identify_buf) {
    if (identify_buf == NULL || channel > 1 || drive > 1) { return EINVAL; }

    block_device_t *block_device = kalloc(sizeof(block_device_t));
    if (block_device == NULL) { kfree(identify_buf); return ENOMEM; }
    block_device->type = DRIVE_ATA;

    ata_drive_t *ata_drive = kalloc(sizeof(ata_drive_t));
    if (ata_drive == NULL) {
        kfree(identify_buf);
        kfree(block_device);
        return ENOMEM;
    }
    ata_drive->channel = channel;
    ata_drive->drive = drive;

    block_device->data = ata_drive;
    block_device->ops.read = ata_read;
    block_device->ops.write = ata_write;

    char *model = kalloc(41);
    if (model == NULL) {
        kfree(identify_buf);
        kfree(ata_drive);
        kfree(block_device);
        return ENOMEM;
    }
    ata_parse_model(identify_buf, model);
    strncpy(block_device->name, model, BLOCK_DEVICE_NAME_MAX - 1);
    kfree(model);

    ata_drive->is_lba48_supported = (identify_buf[83] & (1U << 10U)) && (identify_buf[86] & (1U << 10U));
    if (ata_drive->is_lba48_supported) {
        uint64_t sectors;
        memcpy(&sectors, &identify_buf[100], sizeof(sectors));
        block_device->sector_count = sectors;
    } else {
        uint32_t sectors;
        memcpy(&sectors, &identify_buf[60], sizeof(sectors));
        block_device->sector_count = sectors;
    }

    block_device->sector_size = 512;
    uint16_t word106 = identify_buf[106];
    if ((word106 & 0xC000U) == 0x4000U && (word106 & (1U << 12U))) {
        uint32_t logical_sectors;
        memcpy(&logical_sectors, &identify_buf[117], sizeof(logical_sectors));
        uint64_t logical_size = (uint64_t)logical_sectors * 2U;
        if (logical_size >= 512U) { block_device->sector_size = (size_t)logical_size; }
    }

    LL_APPEND(block_device, g_block_devices);

    kfree(identify_buf);
    return 0;
}

int ata_identify(unsigned char channel, unsigned char drive) {
    if (channel > 1 || drive > 1) { return EINVAL; }

    uint16_t io = channel == ATA_CHANNEL_PRIMARY ? ATA_IO_PRIMARY : ATA_IO_SECONDARY;
    ata_select_drive(channel, drive);

    int rc = ata_wait_status(io, ATA_STAT_BSY, 0);
    if (rc != 0) { return rc; }

    outb(io + ATA_REG_SECTOR_COUNT, 0);
    outb(io + ATA_REG_LBA0, 0);
    outb(io + ATA_REG_LBA1, 0);
    outb(io + ATA_REG_LBA2, 0);

    outb(io + ATA_REG_CMD, ATA_CMD_IDENTIFY);
    uint8_t status = inb(io + ATA_REG_STATUS);
    if (status == 0) { return ENOENT; }

    uint8_t lba1 = inb(io + ATA_REG_LBA1);
    uint8_t lba2 = inb(io + ATA_REG_LBA2);
    if (lba1 != 0 || lba2 != 0) { return ENOENT; }

    rc = ata_wait_status(io, ATA_STAT_DRQ, ATA_STAT_DRQ);
    if (rc != 0) { return rc; }

    uint16_t *identify_buf = kalloc(512);
    if (identify_buf == NULL) { return ENOMEM; }
    ata_transfer_data(io, ATA_REQUEST_READ, identify_buf, 256);

    kdebug("Found drive in channel %d, drive %d", channel, drive);

    return ata_register_drive(channel, drive, identify_buf);
}