/**
 * @file        identify.h
 * @brief       ATA identify header file
 *
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#pragma once

int ata_identify(unsigned char channel, unsigned char drive);