/**
 * @file        ata.h
 * @brief       ATA driver header file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#pragma once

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
    ATA_BUS_PRIMARY         = 0,
    ATA_BUS_SECONDARY       = 1,
};

enum {
    ATA_DRIVE_MASTER        = 0,
    ATA_DRIVE_SLAVE         = 1,
};

#define ATA_IO_PRIMARY      0x1F0
#define ATA_IO_SECONDARY    0x170

#define ATA_CTRL_MASTER     0x3F6
#define ATA_CTRL_SLAVE      0x376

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

#define ATA_CMD_IDENTIFY    0xEC

#define ATA_TIMEOUT_MAX 1000000

int ata_identify(char bus, char drive);