#ifndef BASE_LIMITS_H
#define BASE_LIMITS_H

/**
 * @file limits.h
 *
 * @brief Numeric limits for integer types
 *
 * @note Target architecture: IA-32 (i686).
 *       Assumes 8-bit bytes, 16-bit short, and 32-bit int,
 *       long, and pointers.
 */

/* Character types */
#define CHAR_BIT 8
#define CHAR_MIN (-128)
#define CHAR_MAX 127
#define UCHAR_MAX 255U

/* Short integer types */
#define SHRT_MIN (-32767 - 1)
#define SHRT_MAX 32767
#define USHRT_MAX 65535U

/* Integer types */
#define INT_MIN (-2147483647 - 1)
#define INT_MAX 2147483647
#define UINT_MAX 4294967295U

/* Long integer types (IA-32: 32-bit) */
#define LONG_MIN (-2147483647L - 1)
#define LONG_MAX 2147483647L
#define ULONG_MAX 4294967295UL

/* Long long integer types */
#define LLONG_MIN (-9223372036854775807LL - 1)
#define LLONG_MAX 9223372036854775807LL
#define ULLONG_MAX 18446744073709551615ULL

/* Exact-width integer types */
#define INT8_MIN (-128)
#define INT8_MAX 127

#define INT16_MIN (-32768)
#define INT16_MAX 32767

#define INT32_MIN (-2147483647 - 1)
#define INT32_MAX 2147483647

#define INT64_MIN (-9223372036854775807LL - 1)
#define INT64_MAX 9223372036854775807LL

#define UINT8_MAX 255U
#define UINT16_MAX 65535U
#define UINT32_MAX 4294967295U
#define UINT64_MAX 18446744073709551615ULL

/* Pointer-sized integer types (IA-32: 32-bit) */
#define INTPTR_MIN INT32_MIN
#define INTPTR_MAX INT32_MAX
#define UINTPTR_MAX UINT32_MAX

#endif