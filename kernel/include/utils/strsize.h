/**
 * @file        strsize.h
 * @brief       Size to string utilities header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stddef.h>

static inline size_t strsize_r(size_t size, char *buf);
static inline char *strsize(size_t size);