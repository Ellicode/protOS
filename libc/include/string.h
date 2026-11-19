/**
 * @file        string.h
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#pragma once
#include <stddef.h>

// TODO: memccpy

// TODO: memchr

int memcmp(const void *str1, const void *str2, size_t count);

void *memcpy(void *__restrict dst, const void *__restrict src, size_t len);

void *memmove(void *dst, const void *src, size_t len);

void *memset(void *dst, int val, size_t len);

// TODO: stpcpy

// TODO: stpncpy

char *strcat(char *__restrict dst, const char *__restrict src);

char *strchr(const char *s, int c);

int strcmp(const char *s1, const char *s2);

// TODO: strcoll

// TODO: strcoll_l (needs locale_t)

char *strcpy(char *__restrict dst, const char *__restrict src);

// TODO: strcspn

// TODO: strdup (needs malloc)

char *strerror(int errnum);

// TODO: strerror_l (needs locale_t)

int strerror_r(int errnum, char *strerrbuf, size_t buflen);

size_t strlen(const char *s);

// TODO: strncat

int strncmp(const char *s1, const char *s2, size_t n);

char *strncpy(char *__restrict dst, const char *__restrict src, size_t n);

// TODO: strndup (needs malloc)

// TODO: strnlen

// TODO: strpbrk

char *strrchr(const char *s, int c);

// TODO: strsignal

// TODO: strspn

// TODO: strstr

char *strtok(char *__restrict s, const char *__restrict delim);

char *strtok_r(char *__restrict s, const char *__restrict delim, char **__restrict saveptr);

// TODO: strxfrm

// TODO: strxfrm_l (needs locale_t)
