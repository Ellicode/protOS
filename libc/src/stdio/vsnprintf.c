/**
 * @file        vsnprintf.c
 * @author      Elliot Laborieux
 * @copyright   Copyright (c) 2026 Ellicode
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include "string.h"

static char *itos(int64_t num) {
    static char str[21];
    int i = 0;
    int isNegative = 0;
    if (num < 0) {
        isNegative = 1;
        num = -num;
    }

    do {
        str[i++] = (num % 10) + '0';
    } while ((num /= 10) > 0);

    if (isNegative) {
        str[i++] = '-';
    }
    str[i] = '\0';
    for (int j = 0; j < i / 2; j++){
        char temp = str[j];
        str[j] = str[i - j - 1];
        str[i - j - 1] = temp;
    }
    return str;
}

static char *htos(uint64_t value) {
    static char str[17]; 
    const char *hex_digits = "0123456789ABCDEF";

    if (value == 0) {
        str[0] = '0';
        str[1] = '\0';
        return str;
    }

    str[16] = '\0';
    
    int i = 15; 
    
    while (value != 0) {
        str[i--] = hex_digits[value & 0xFU];
        value >>= 4U;
    }

    return &str[i + 1];
};

static char *dtos(double num, int precision, char *buffer) {
    int pos = 0;

    if (num < 0.0) {
        buffer[pos++] = '-';
        num = -num;
    }

    double rounding = 0.5;
    for (int i = 0; i < precision; ++i) {
        rounding /= 10.0;
    }
    num += rounding;

    long long int_part = (long long)num;
    double frac_part = num - (double)int_part;

    int int_start = pos;
    if (int_part == 0) {
        buffer[pos++] = '0';
    } else {
        long long temp = int_part;
        while (temp > 0) {
            buffer[pos++] = (char)((temp % 10) + '0');
            temp /= 10;
        }
        for (int i = int_start, j = pos - 1; i < j; i++, j--) {
            char temp_char = buffer[i];
            buffer[i] = buffer[j];
            buffer[j] = temp_char;
        }
    }

    if (precision > 0) {
        buffer[pos++] = '.';
        for (int i = 0; i < precision; i++) {
            frac_part *= 10.0;
            int digit = (int)frac_part;
            buffer[pos++] = (char)(digit + '0');
            frac_part -= (double)digit;
        }
    }

    buffer[pos] = '\0';
    return buffer;
}

static char *ctos(char c) {
    static char str[2];
    str[0] = c;
    str[1] = '\0';
    return str;
}

int vsnprintf(char *restrict str, size_t size, const char *restrict format, va_list args) {
    size_t written = 0;
    char float_buf[64];

    #define EMIT(c) do { \
        if (size > 0 && written < size - 1) { \
            str[written] = (c); \
        } \
        written++; \
    } while(0)

    for (size_t i = 0; format[i] != '\0'; i++) {
        if (format[i] == '%') {
            i++;
            if (format[i] == '\0') { break; }

            bool left_align = false;
            char pad_char = ' ';
            size_t width = 0;
            int precision = -1; 

            while (format[i] == '-' || format[i] == '0') {
                if (format[i] == '-') { left_align = true; }
                if (format[i] == '0') { pad_char = '0'; }
                i++;
            }
            if (left_align) { pad_char = ' '; }

            while (format[i] >= '0' && format[i] <= '9') {
                width = (width * 10) + (format[i] - '0');
                i++;
            }

            if (format[i] == '.') {
                i++;
                precision = 0;
                if (format[i] == '*') {
                    precision = va_arg(args, int);
                    i++;
                }
                while (format[i] >= '0' && format[i] <= '9') {
                    precision = (precision * 10) + (format[i] - '0');
                    i++;
                }
            }

            const char *arg_str = NULL;
            size_t len = 0;

            if (format[i] == 'd' || format[i] == 'i') {
                int value = va_arg(args, int);
                arg_str = itos(value);
                len = strlen(arg_str);
            } else if (format[i] == 'x') {
                uint64_t value = va_arg(args, uint64_t);
                arg_str = htos(value);
                len = strlen(arg_str);
            } else if (format[i] == 's') {
                arg_str = va_arg(args, char *);
                if (arg_str == NULL) {
                    arg_str = "(null)";
                }
                len = strlen(arg_str);
                if (precision >= 0 && (size_t)precision < len) {
                    len = precision;
                }
            } else if (format[i] == 'f') {
                double value = va_arg(args, double);
                int p = (precision >= 0) ? precision : 6; 
                arg_str = dtos(value, p, float_buf);
                len = strlen(arg_str);
            } else if (format[i] == 'c') {
                char value = va_arg(args, int);
                arg_str = ctos(value);
                len = strlen(arg_str);
            } else if (format[i] == '%') {
                EMIT('%');
                continue;
            } else {
                EMIT('%');
                EMIT(format[i]);
                continue;
            }

            // 5. Output with alignment and padding
            size_t pad_len = (width > len) ? (width - len) : 0;

            if (!left_align) {
                for (size_t p = 0; p < pad_len; p++) { EMIT(pad_char); }
            }

            for (size_t c = 0; c < len; c++) {
                EMIT(arg_str[c]);
            }

            if (left_align) {
                for (size_t p = 0; p < pad_len; p++) { EMIT(' '); }
            }
        } else {
            EMIT(format[i]);
        }
    }

    #undef EMIT

    if (size > 0) {
        if (written < size) {
            str[written] = '\0';
        } else {
            str[size - 1] = '\0';
        }
    }

    return (int)written;
}
