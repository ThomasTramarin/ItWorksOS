#ifndef KLIB_CONV_H
#define KLIB_CONV_H

#include <base/stddef.h>
#include <base/stdint.h>

/*
 * Supported numeric bases.
 */
#define CONV_BASE_2 2
#define CONV_BASE_8 8
#define CONV_BASE_10 10
#define CONV_BASE_16 16

/*
 * Maximum buffer sizes, including the terminating '\0'.
 */
#define CONV_MAX_CHARS_32_BASE_2 33
#define CONV_MAX_CHARS_32_BASE_8 12
#define CONV_MAX_CHARS_32_BASE_10 12
#define CONV_MAX_CHARS_32_BASE_16 9

#define CONV_MAX_CHARS_64_BASE_2 65
#define CONV_MAX_CHARS_64_BASE_8 23
#define CONV_MAX_CHARS_64_BASE_10 21
#define CONV_MAX_CHARS_64_BASE_16 17

/*
 * Conversion errors.
 */
enum conv_error {
  CONV_EINVAL = -1,
  CONV_ERANGE = -2,
};

/**
 * @brief Converts a signed integer to its ASCII representation.
 *
 * For base 10, negative values are represented with a '-' sign.
 * For other bases, values are treated as unsigned bit patterns.
 *
 * @param value Value to convert
 * @param str Destination buffer
 * @param size Destination buffer size, including the null terminator
 * @param base Numeric base (2, 8, 10 or 16)
 *
 * @return Number of characters written (>= 1, excluding '\0') on success.
 * @return CONV_EINVAL for invalid arguments or base.
 * @return CONV_ERANGE if the destination buffer is too small.
 */
int32_t conv_itoa32(int32_t value, char *str, size_t size, uint8_t base);
int32_t conv_itoa64(int64_t value, char *str, size_t size, uint8_t base);

/**
 * @brief Converts an unsigned integer to its ASCII representation.
 *
 * @param value Value to convert
 * @param str Destination buffer
 * @param size Destination buffer size, including the null terminator
 * @param base Numeric base (2, 8, 10 or 16)
 *
 * @return Number of characters written (>= 1, excluding '\0') on success.
 * @return CONV_EINVAL for invalid arguments or base.
 * @return CONV_ERANGE if the destination buffer is too small.
 */
int32_t conv_utoa32(uint32_t value, char *str, size_t size, uint8_t base);
int32_t conv_utoa64(uint64_t value, char *str, size_t size, uint8_t base);

/**
 * @brief Converts an ASCII string to a signed integer.
 *
 * The entire string must contain a valid number.
 * An optional leading '+' or '-' is accepted.
 *
 * @param str Null-terminated input string
 * @param base Numeric base (2, 8, 10 or 16)
 * @param result Destination for the converted value
 *
 * @return 0 on success.
 * @return CONV_EINVAL for invalid input or arguments.
 * @return CONV_ERANGE if the result is outside the target signed range.
 */
int32_t conv_atoi32(const char *str, uint8_t base, int32_t *result);
int32_t conv_atoi64(const char *str, uint8_t base, int64_t *result);

/**
 * @brief Converts an ASCII string to an unsigned integer.
 *
 * The entire string must contain a valid number.
 * A leading sign is not accepted.
 *
 * @param str Null-terminated input string
 * @param base Numeric base (2, 8, 10 or 16)
 * @param result Destination for the converted value
 *
 * @return 0 on success.
 * @return CONV_EINVAL for invalid input or arguments.
 * @return CONV_ERANGE if the result is outside the target unsigned range.
 */
int32_t conv_atou32(const char *str, uint8_t base, uint32_t *result);
int32_t conv_atou64(const char *str, uint8_t base, uint64_t *result);

#endif
