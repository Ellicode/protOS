/**
 * @file        sse.h
 * @brief       SSE Initialization header file
 * 
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once

#define CPUID_FEAT_FPU  (1ULL << 0U)
#define CPUID_FEAT_SSE  (1ULL << 25U)
#define CPUID_FEAT_SSE2 (1ULL << 26U)

// TODO: Replace with g_is_sse_init
extern char g_sse_enabled;

int fpu_sse_init();