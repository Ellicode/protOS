/**
 * @file        string.h
 * @brief       Standard string operations header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stdarg.h>
#include <stddef.h>

long strtol(const char *nptr, char **endptr, int base);
int atoi(const char *nptr);
int vsnprintf(char *str, size_t size, const char *format, va_list args);
int snprintf(char *str, size_t size, const char *format, ...);
char *strdup(const char *s);