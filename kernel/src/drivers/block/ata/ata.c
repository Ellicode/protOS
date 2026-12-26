/**
 * @file        ata.c
 * @brief       ATA driver source file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#include <errno.h>
#include <string.h>
#include <stdint.h>
#include "drivers/block/ata/ata.h"
#include "drivers/block/ata/identify.h"
#include "block/part.h"
#include "debug/logger.h"
#include "mem/heap.h"
#include "utils/io.h"
#include "utils/ll.h"
#include "sched/thread.h"

ata_channel_t channels[2];

// I'm still pretty unsatisfied with this driver but i guess that's alright for now

static void ata_400ns_delay(uint16_t control) {
    for (int i = 0; i < 4; i++) {
        inb(control);
    }
}

void ata_select_drive(unsigned char channel, unsigned char drive) {
    uint16_t control = channel == ATA_CHANNEL_PRIMARY ? ATA_CTRL_PRIMARY : ATA_CTRL_SECONDARY;
    uint16_t io = channel == ATA_CHANNEL_PRIMARY ? ATA_IO_PRIMARY : ATA_IO_SECONDARY;
    uint8_t value = 0xE0U | (drive << 4U);

    outb(io + ATA_REG_DRIVE, value);

    ata_400ns_delay(control);
}

int ata_wait_status(uint16_t io, uint8_t mask, uint8_t value) {
    int last_error = ETIMEDOUT;

    for (uint32_t retry = 0; retry < ATA_RETRIES_MAX; retry++) {
        for (uint32_t i = 0; i < ATA_TIMEOUT_MAX; i++) {
            uint8_t status = inb(io + ATA_REG_STATUS);

            if (status == 0xFF) {
                last_error = ENODEV;
                break;
            }

            if (status & ATA_STAT_ERR) {
                last_error = EIO;
                break;
            }

            if ((status & mask) == value) {
                return 0;
            }
        }
    }

    return last_error;
}

static int ata_wait_irq(ata_channel_t *channel) {
    if (channel == NULL) { return EINVAL; }

    thread_wrapper_t *wrapper = kalloc(sizeof(thread_wrapper_t));
    if (wrapper == NULL) { return -ENOMEM; }

    int irqs = ticketlock_lock(&channel->irq_wait.lock);
    if (channel->irq_pending) {
        channel->irq_pending = 0;
        ticketlock_unlock(&channel->irq_wait.lock, irqs);
        kfree(wrapper);
    } else {
        wrapper->thread = g_curr_thread;
        LL_APPEND(wrapper, channel->irq_wait.head);
        g_curr_thread->state = THREAD_BLOCKED;
        ticketlock_unlock(&channel->irq_wait.lock, irqs);

        sched_yield();

        irqs = ticketlock_lock(&channel->irq_wait.lock);
        channel->irq_pending = 0;
        ticketlock_unlock(&channel->irq_wait.lock, irqs);
    }

    if (channel->status & ATA_STAT_ERR) { return EIO; }
    if (channel->status & ATA_STAT_DF) { return EIO; }

    return channel->status;
}

static int ata_wait(ata_channel_t *channel, uint8_t mask, uint8_t value, unsigned char poll) {
    if (poll) {
        return ata_wait_status(channel->io, mask, value);
    }
    int status = ata_wait_irq(channel);
    if (status < 0) { return status; }
    if ((status & mask) == value) { return 0; }
    return EIO;
}

void ata_transfer_data(uint16_t io, unsigned char operation, uint16_t *buffer, size_t word_count) {
    for (uint32_t i = 0; i < word_count; i++) {
        if (operation == ATA_REQUEST_READ) {
            buffer[i] = inw(io + ATA_REG_DATA);
        } else {
            outw(io + ATA_REG_DATA, buffer[i]);
        }
    }
}

static ata_request_t *ata_queue_pop(unsigned char channel) {
    int lock = ticketlock_lock(&channels[channel].lock);
    ata_request_t *request = channels[channel].requests;
    if (request != NULL) {
        LL_UNLINK(request, channels[channel].requests);
    }
    ticketlock_unlock(&channels[channel].lock, lock);

    return request;
}

void ata_handle_irq(unsigned char channel) {
    if (channel > 1) { return; }

    ata_channel_t *ch = &channels[channel];
    uint8_t status = inb(ch->io + ATA_REG_STATUS);

    int irqs = ticketlock_lock(&ch->irq_wait.lock);
    ch->status = status;
    ch->irq_pending = 1;
    ticketlock_unlock(&ch->irq_wait.lock, irqs);

    wait_queue_wake_all(&ch->irq_wait);
}

static int ata_execute_request(ata_request_t *request) {
    if (request == NULL || request->drive == NULL || request->buffer == NULL) { return EINVAL; }
    if (request->operation != ATA_REQUEST_READ && request->operation != ATA_REQUEST_WRITE) { return EINVAL; }

    uint16_t io = request->drive->channel == ATA_CHANNEL_PRIMARY ? ATA_IO_PRIMARY : ATA_IO_SECONDARY;
    uint32_t sector_count = (uint32_t)request->sector_count;
    ata_select_drive(request->drive->channel, request->drive->drive);

    ata_channel_t *chan = &channels[request->drive->channel];

    int rc = ata_wait_status(chan->io, ATA_STAT_BSY, 0);
    if (rc != 0) { return rc; }

    if (request->drive->is_lba48_supported) {
        if (sector_count == 0 || sector_count > (UINT16_MAX + 1)) { return EINVAL; }
        if (request->lba > 0x0000FFFFFFFFFFFFULL) { return EINVAL; }
    } else {
        if (sector_count == 0 || sector_count > (UINT8_MAX + 1)) { return EINVAL; }
        if (request->lba >= (1ULL << 28U)) { return EINVAL; }
    }

    int irqs = ticketlock_lock(&chan->irq_wait.lock);
    chan->irq_pending = 0;

    if (request->drive->is_lba48_supported) {
        outb(io + ATA_REG_SECTOR_COUNT, (uint8_t)(sector_count >> 8U));
        outb(io + ATA_REG_LBA0, (uint8_t)(request->lba >> 24U));
        outb(io + ATA_REG_LBA1, (uint8_t)(request->lba >> 32U));
        outb(io + ATA_REG_LBA2, (uint8_t)(request->lba >> 40U));

        outb(io + ATA_REG_SECTOR_COUNT, (uint8_t)(sector_count == (UINT16_MAX + 1) ? 0 : sector_count));
        outb(io + ATA_REG_LBA0, (uint8_t)request->lba);
        outb(io + ATA_REG_LBA1, (uint8_t)(request->lba >> 8U));
        outb(io + ATA_REG_LBA2, (uint8_t)(request->lba >> 16U));

        outb(io + ATA_REG_CMD, request->operation == ATA_REQUEST_READ ? ATA_CMD_READ_SECT_EXT : ATA_CMD_WRITE_SECT_EXT);
    } else {
        outb(io + ATA_REG_SECTOR_COUNT, (uint8_t)(sector_count == (UINT8_MAX + 1) ? 0 : sector_count));
        outb(io + ATA_REG_LBA0, (uint8_t)request->lba);
        outb(io + ATA_REG_LBA1, (uint8_t)(request->lba >> 8U));
        outb(io + ATA_REG_LBA2, (uint8_t)(request->lba >> 16U));

        outb(io + ATA_REG_CMD, request->operation == ATA_REQUEST_READ ? ATA_CMD_READ_SECT : ATA_CMD_WRITE_SECT);
    }

    ticketlock_unlock(&chan->irq_wait.lock, irqs);

    uint16_t *buffer = request->buffer;

    for (uint32_t sector = 0; sector < sector_count; sector++) {
        rc = ata_wait(chan, ATA_STAT_DRQ, ATA_STAT_DRQ, request->poll);
        if (rc != 0) { return rc; }
        uint16_t *ptr = buffer + (sector * 256U);
        ata_transfer_data(io, request->operation, ptr, 256U);
    }

    rc = ata_wait_status(chan->io, ATA_STAT_BSY, 0);
    if (rc != 0) { return rc; }

    if (request->operation == ATA_REQUEST_WRITE) {
        outb(io + ATA_REG_CMD, ATA_CMD_CACHE_FLUSH);

        rc = ata_wait_status(chan->io, ATA_STAT_BSY, 0);
        if (rc != 0) { return rc; }
    }

    uint8_t status = inb(io + ATA_REG_STATUS);
    if (status & ATA_STAT_ERR) { return EIO; }

    return 0;
}

static int ata_submit(ata_channel_t *channel, ata_request_t *request) {
    if (channel == NULL || request == NULL) { return EINVAL; }

    // kdebug("\e[2m(ata) request { sector_count=%d, buffer=%x, drive={ channel=%d, drive=%d, lba48=%d }, lba=%d, op=%d, poll=%d, status=%d }\e[0m", request->sector_count, request->buffer, request->drive->channel, request->drive->drive, request->drive->is_lba48_supported, request->lba, request->operation, request->poll, request->status);

    if (request->poll) {
        request->status = ata_execute_request(request);
        return request->status;
    }

    int lock = ticketlock_lock(&channel->lock);
    LL_APPEND(request, channel->requests);
    ticketlock_unlock(&channel->lock, lock);

    wait_queue_wake_all(&channel->worker_wait);

    return wait_queue_sleep(&request->queue, g_curr_thread);
}

static void ata_worker(uint64_t channel) {
    while (1) {
        ata_request_t *request = ata_queue_pop((unsigned char)channel);
        if (request == NULL) {
            sched_yield();
            continue;
        }

        request->status = ata_execute_request(request);
        if (request->status != 0) {
            kwarn("ATA %s request has resulted in an error: %s", request->operation == ATA_REQUEST_READ ? "READ" : "WRITE", strerror(request->status));
        }
        wait_queue_wake_all(&request->queue);
    }
}

static void ata_init_channel(unsigned char channel) {
    uint16_t io = channel == ATA_CHANNEL_PRIMARY ? ATA_IO_PRIMARY : ATA_IO_SECONDARY;
    uint16_t control = channel == ATA_CHANNEL_PRIMARY ? ATA_CTRL_PRIMARY : ATA_CTRL_SECONDARY;
    outb(control, 0); // Enable interrupt reporting

    ata_channel_t *chan = &channels[channel];

    chan->control   = control;
    chan->io        = io;
    chan->requests  = NULL;
    chan->worker    = kthread_create(ata_worker, channel);
    ticketlock_init(&chan->lock);

    chan->irq_wait.head     = NULL;
    chan->worker_wait.head  = NULL;
    chan->irq_pending       = 0;
    ticketlock_init(&chan->irq_wait.lock);
    ticketlock_init(&chan->worker_wait.lock);
}

static int ata_request(struct block_device_t *dev, lba_t lba, size_t count, void *buffer, uint16_t flags, unsigned char operation) {
    if (dev == NULL || buffer == NULL) { return EINVAL; }
    if (dev->type != DRIVE_ATA || lba + count > dev->sector_count) { return EINVAL; }
    if (count == 0) { return 0; }
    if (operation != ATA_REQUEST_READ &&
        operation != ATA_REQUEST_WRITE) {
        return EINVAL;
    }

    ata_drive_t *drive = (ata_drive_t *)dev->data;
    ata_channel_t *chan = &channels[drive->channel];

    ata_request_t *request = kalloc(sizeof(ata_request_t));
    if (request == NULL) { 
        return ENOMEM; 
    }
    
    request->sector_count = count;
    request->buffer = buffer;
    request->drive = drive;
    request->lba = lba;
    request->operation = operation;
    request->poll = flags & D_POLL;
    
    int submit_res = ata_submit(chan, request);
    if (submit_res != 0) {
        kfree(request);
        return submit_res;
    }

    int res = request->status;
    kfree(request);

    // kdebug("\e[2m(ata) request complete { status=%d }\e[0m", res);

    return res;
}

int ata_read(struct block_device_t *dev, lba_t lba, size_t count, void *buffer, uint16_t flags) {
    return ata_request(dev, lba, count, buffer, flags, ATA_REQUEST_READ);
}

int ata_write(struct block_device_t *dev, lba_t lba, size_t count, const void *buffer, uint16_t flags) {
    return ata_request(dev, lba, count, (void *)buffer, flags, ATA_REQUEST_WRITE);
}

int ata_init() {
    ata_init_channel(ATA_CHANNEL_PRIMARY);
    ata_init_channel(ATA_CHANNEL_SECONDARY);

    int rc;
    // Check for floating bus first
    if (inb(ATA_IO_PRIMARY + ATA_REG_STATUS) != 0xFF) {
        rc = ata_identify(ATA_CHANNEL_PRIMARY, ATA_DRIVE_MASTER);
        if (!(rc == 0 || rc == ENOENT)) { return rc; }
        rc = ata_identify(ATA_CHANNEL_PRIMARY, ATA_DRIVE_SLAVE);
        if (!(rc == 0 || rc == ENOENT)) { return rc; }
    }

    if (inb(ATA_IO_SECONDARY + ATA_REG_STATUS) != 0xFF) {
        rc = ata_identify(ATA_CHANNEL_SECONDARY, ATA_DRIVE_MASTER);
        if (!(rc == 0 || rc == ENOENT)) { return rc; }
        rc = ata_identify(ATA_CHANNEL_SECONDARY, ATA_DRIVE_SLAVE);
        if (!(rc == 0 || rc == ENOENT)) { return rc; }
    }

    return 0;
}