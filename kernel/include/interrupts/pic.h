/**
 * @file        pic.h
 * @brief       Programmable Interrupt Controller header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
*/

#pragma once

#define PIC_MASTER          0x20
#define PIC_COMMAND_MASTER  PIC_MASTER
#define PIC_DATA_MASTER     (PIC_MASTER+1)

#define PIC_SLAVE           0xA0
#define PIC_COMMAND_SLAVE   PIC_SLAVE
#define PIC_DATA_SLAVE      (PIC_SLAVE+1)

#define ICW_1               0x11
#define ICW_2_M             0x20
#define ICW_2_S             0x28
#define ICW_3_M             0x04
#define ICW_3_S             0x02
#define ICW_4               0x01

void pic_disable();
void pic_init();