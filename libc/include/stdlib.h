/**
 * @file        stdlib.h
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once

// Unsuccessful termination for exit(); evaluates to a non-zero value.
#define EXIT_FAILURE    1

// Successful termination for exit(); evaluates to 0.
#define EXIT_SUCCESS    0

// TODO: a64l

// TODO: abort

// TODO: abs

// TODO: atof

int atoi(const char *nptr);

// TODO: atol

// TODO: atoll

// TODO: bsearch

// TODO: calloc

// TODO: div

// TODO: drand48

// TODO: erand48

__attribute__((noreturn)) void exit(int status);

// TODO: free

// TODO: getenv

// TODO: getsubopt

// TODO: grantpt

// TODO: initstate

// TODO: jrand48

// TODO: l64a

// TODO: labs

// TODO: lcong48

// TODO: ldiv

// TODO: llabs

// TODO: lldiv

// TODO: lrand48

// TODO: malloc

// TODO: mblen

// TODO: mbstowcs

// TODO: mbtowc

// TODO: mkdtemp

// TODO: mkstemp

// TODO: mrand48

// TODO: nrand48

// TODO: posix_memalign

// TODO: posix_openpt

// TODO: ptsname

// TODO: putenv

// TODO: qsort

// TODO: rand

// TODO: rand_r

// TODO: random

// TODO: realloc

// TODO: realpath

// TODO: seed48

// TODO: setenv

// TODO: setkey

// TODO: setstate

// TODO: srand

// TODO: srand48

// TODO: srandom

// TODO: strtod

// TODO: strtof

long strtol(const char *__restrict nptr, char **__restrict endptr, int base);

// TODO: strtold

// TODO: strtoll

// TODO: strtoul

// TODO: strtoull

// TODO: system

// TODO: unlockpt

// TODO: unsetenv

// TODO: wcstombs

// TODO: wctomb