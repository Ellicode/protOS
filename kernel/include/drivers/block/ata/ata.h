/**
 * @file        ata.h
 * @brief       ATA driver header file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "block/part.h"
#include "utils/queue.h"

enum {
    ATA_REG_DATA            = 0,
    ATA_REG_ERROR           = 1,
    ATA_REG_FEATURES        = 1,
    ATA_REG_SECTOR_COUNT    = 2,
    ATA_REG_LBA0            = 3,
    ATA_REG_LBA1            = 4,
    ATA_REG_LBA2            = 5,
    ATA_REG_DRIVE           = 6,
    ATA_REG_STATUS          = 7,
    ATA_REG_CMD             = 7,
};

enum {
    ATA_REG_ALT_STATUS      = 0,
    ATA_REG_DEV_CONTROL     = 0,
    ATA_REG_DRV_ADDR        = 1,
};

enum {
    ATA_CHANNEL_PRIMARY     = 0,
    ATA_CHANNEL_SECONDARY   = 1,
};

enum {
    ATA_DRIVE_MASTER        = 0,
    ATA_DRIVE_SLAVE         = 1,
};

enum {
    ATA_REQUEST_READ        = 0,
    ATA_REQUEST_WRITE       = 1,
};

#define ATA_IO_PRIMARY      0x1F0
#define ATA_IO_SECONDARY    0x170

#define ATA_CTRL_PRIMARY    0x3F6
#define ATA_CTRL_SECONDARY  0x376

#define ATA_ERR_AMNF    (1U << 0U)
#define ATA_ERR_TKZNF   (1U << 1U)
#define ATA_ERR_ABRT    (1U << 2U)
#define ATA_ERR_MCR     (1U << 3U)
#define ATA_ERR_IDNF    (1U << 4U)
#define ATA_ERR_MC      (1U << 5U)
#define ATA_ERR_UNC     (1U << 6U)
#define ATA_ERR_BBK     (1U << 7U)

#define ATA_HEAD_DRV    (1U << 4U)
#define ATA_HEAD_LBA    (1U << 4U)

#define ATA_STAT_ERR    (1U << 0U)
#define ATA_STAT_IDX    (1U << 1U)
#define ATA_STAT_CORR   (1U << 2U)
#define ATA_STAT_DRQ    (1U << 3U)
#define ATA_STAT_SRV    (1U << 4U)
#define ATA_STAT_DF     (1U << 5U)
#define ATA_STAT_RDY    (1U << 6U)
#define ATA_STAT_BSY    (1U << 7U)

#define ATA_CMD_IDENTIFY        0xEC
#define ATA_CMD_READ_SECT       0x20
#define ATA_CMD_READ_SECT_EXT   0x24
#define ATA_CMD_WRITE_SECT      0x30
#define ATA_CMD_WRITE_SECT_EXT  0x34
#define ATA_CMD_CACHE_FLUSH     0xE7

#define ATA_TIMEOUT_MAX 1000000
#define ATA_RETRIES_MAX 3

typedef struct ata_drive_t {
    unsigned char channel;
    unsigned char drive;

    bool is_lba48_supported;
} ata_drive_t;

typedef struct ata_request_t {
    lba_t                   lba;
    size_t                  sector_count;

    unsigned char           operation;
    unsigned char           poll;
    
    uint16_t                *buffer;
    int                     status;
    wait_queue_t            queue;
    ata_drive_t             *drive;

    struct ata_request_t    *next;
    struct ata_request_t    *prev;
} ata_request_t;


typedef struct ata_channel_t {
    uint16_t        io;
    uint16_t        control;

    thread_t        *worker;
    wait_queue_t    irq_wait;
    wait_queue_t    worker_wait;
    ticketlock_t    lock;
    uint8_t         status;
    unsigned char   irq_pending;

    ata_request_t   *requests;
} ata_channel_t;

int ata_init();
void ata_select_drive(unsigned char channel, unsigned char drive);
int ata_wait_status(uint16_t io, uint8_t mask, uint8_t value);
void ata_transfer_data(uint16_t io, unsigned char operation, uint16_t *buffer, size_t word_count);
void ata_handle_irq(unsigned char channel);

int ata_read(struct block_device_t *dev, lba_t lba, size_t count, void *buffer, uint16_t flags);
int ata_write(struct block_device_t *dev, lba_t lba, size_t count, const void *buffer, uint16_t flags);