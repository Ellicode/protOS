/**
 * @file        ll.h
 * @brief       Linked list utilities header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stddef.h>

#define LL_UNLINK(item, list) do {                  \
    if ((item)->next != NULL) {                     \
        (item)->next->prev = (item)->prev;          \
    } else {                                        \
        (list)->prev = (item)->prev;                \
    }                                               \
    if ((item) != (list)) {                         \
        (item)->prev->next = (item)->next;          \
    } else {                                        \
        (list) = (item)->next;                      \
    }                                               \
} while(0)

#define LL_APPEND(item, list) do {    \
    (item)->next = NULL;              \
    if ((list) == NULL) {             \
        (item)->prev = (item);        \
        (list) = (item);              \
    } else {                          \
        (item)->prev = (list)->prev;  \
        (list)->prev->next = (item);  \
        (list)->prev = (item);        \
    }                                 \
} while (0)

