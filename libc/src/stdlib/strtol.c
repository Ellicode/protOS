/**
 * @file        strtol.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stdint.h>
#include <stddef.h>

long strtol(const char *restrict nptr, char **restrict endptr, int base) {
    const char *s = nptr;
    unsigned long acc = 0;
    int c;
    uint8_t neg = 0;
    uint8_t any = 0;

    while ((c = *s) == ' ' || (c == '\t') || (c == '\n') || 
           (c == '\v') || (c == '\f') || (c == '\r')) {
        s++;
    }

    if (*s == '-') {
        neg = 1;
        s++;
    } else if (*s == '+') {
        s++;
    }

    if (base == 0) {
        if (*s == '0' && (s[1] == 'x' || s[1] == 'X')) {
            s += 2;
            base = 16;
        } else if (*s == '0') {
            s++;
            base = 8;
        } else {
            base = 10;
        }
    } else if (base == 16 && *s == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s += 2;
    }

    for (c = *s; ; c = *++s) {
        int val = -1;
        if (c >= '0' && c <= '9') {
            val = c - '0';
        } else if (c >= 'a' && c <= 'z') {
            val = c - 'a' + 10;
        } else if (c >= 'A' && c <= 'Z') {
            val = c - 'A' + 10;
        }

        if (val < 0 || val >= base) {
            break;
        }

        any = 1;
        acc = (acc * base) + val;
    }

    long res = (long)acc;
    if (neg) {
        res = -res;
    }

    if (endptr != NULL) {
        *endptr = (char *)(any ? s : nptr);
    }

    return res;
}