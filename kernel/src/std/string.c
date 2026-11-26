/**
 * @file        string.c
 * @brief       Standard string operations source file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stddef.h>
#include <string.h>
#include "mem/heap.h"

char *strndup(const char *s, size_t n) {
    char *new = kalloc(n + 1);
    if (new == NULL) { return NULL; }
    strncpy(new, s, n);
    new[strlen(s)] = '\0';
    return new;
}

char *strdup(const char *s) {
    return strndup(s, strlen(s));
}