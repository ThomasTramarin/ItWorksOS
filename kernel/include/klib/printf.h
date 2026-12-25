#ifndef KLIB_PRINTF_H
#define KLIB_PRINTF_H

#include <base/stdarg.h>
#include <base/stddef.h>

/**
 * @file printf.h
 *
 * Supported format features:
 * - Conversions:
 *     %%     literal '%'
 *     %c     single character
 *     %s     null-terminated string ("(null)" if NULL)
 *     %d/%i  signed decimal integer (32/64-bit)
 *     %u     unsigned decimal integer (32/64-bit)
 *     %b     unsigned binary integer (32/64-bit)
 *     %o     unsigned octal integer (32/64-bit)
 *     %x/%X  unsigned hexadecimal (lowercase / uppercase; 32/64-bit)
 *     %p     pointer with "0x" prefix (32/64-bit)
 * - Width:
 *     %N     minimum field width (space-padded, right-aligned)
 *     %*     dynamic width from va_list (negative = left-aligned)
 * - Length modifiers (for integer conversions):
 *     hh     signed/unsigned char (8-bit, truncated from int; 32-bit path)
 *     h      short / unsigned short (16-bit, truncated from int; 32-bit path)
 *     l      long / unsigned long (64-bit path on LP64, 32-bit otherwise)
 *     ll     long long / unsigned long long (always 64-bit path)
 *     z      ptrdiff_t / size_t (32-bit path on 32-bit architectures; 64-bit if
 *            sizeof(size_t) == 8)
 */

/**
 * @brief Format a string using a va_list.
 *
 * Returns the number of characters that would have been written.
 */
int vsnprintf(char *buf, size_t size, const char *fmt, va_list args);

/**
 * @brief Format a string into a buffer.
 *
 * Returns the number of characters that would have been written.
 */
int snprintf(char *buf, size_t size, const char *fmt, ...);

#endif