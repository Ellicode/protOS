/**
 * @file        symbols.h
 * @brief       Debug symbols header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

char *symbols_get(uint64_t addr, int *off);
int symbols_init();