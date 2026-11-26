/**
 * @file        serial.h
 * @brief       Serial utilities source file
 * @note        https://osdev.wiki/wiki/Serial_Ports
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include "utils/io.h"
#include "debug/logger.h"
#include "drivers/serial.h"

int serial_init() {
    outb(SERIAL_PORT + 1, 0x01);  // Disable all interrupts
    outb(SERIAL_PORT + 3, 0x80);  // Enable DLAB (set baud rate divisor)
    outb(SERIAL_PORT + 0, 0x03);  // Set divisor to 3 (lo byte) 38400 baud
    outb(SERIAL_PORT + 1, 0x00);  // (hi byte)
    outb(SERIAL_PORT + 3, 0x03);  // 8 bits, no parity, one stop bit
    outb(SERIAL_PORT + 2, 0xC7);  // Enable FIFO, clear them, with 14-byte threshold
    outb(SERIAL_PORT + 4, 0x0B);  // IRQs enabled, RTS/DSR set
    outb(SERIAL_PORT + 4, 0x1E);  // Set in loopback mode, test the serial chip
    outb(SERIAL_PORT + 0, 0xAE);  // Test serial chip (send byte 0xAE and check if serial returns same byte)

    // Check if serial is faulty (i.e: not same byte as sent)
    if (inb(SERIAL_PORT + 0) != 0xAE) {
        return -1;
    }

    // If serial is not faulty set it in normal operation mode
    // (not-loopback with IRQs enabled and OUT#1 and OUT#2 bits enabled)
    outb(SERIAL_PORT + 4, 0x0F);
    
    return 0;
}

static inline unsigned int is_transmit_empty() {
    return inb(SERIAL_PORT + 5) & 0x20U;
}

void serial_write(char c) {
    while (is_transmit_empty() == 0) {};
    outb(SERIAL_PORT, c);
}

static inline unsigned int is_data_ready() {
    return inb(SERIAL_PORT + 5) & 0x01U;
}

char serial_read() {
    while (is_data_ready() == 0) {};
    return inb(SERIAL_PORT);
}

void serial_irq_handler() {
    char c = serial_read();
    if (c == 0x7F)  { 
        serial_write('\b');
        print_char('\b');
        serial_write(' ');
        print_char(' ');
        serial_write('\b');
        print_char('\b');
        // TODO: WTF IS THAT
        return;
    }
    if (c == 0xD)   { c = '\n'; }
    serial_write(c);
    print_char(c);
    // TODO: Replace with actual TTY logic
}