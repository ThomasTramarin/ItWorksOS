#include <base/limits.h>
#include <base/stdbool.h>
#include <kernel/debug.h>
#include <klib/string.h>

#include <klib/conv.h>
#include <klib/ctype.h>
#include <klib/memory.h>
#include <klib/string.h>

static bool conv_valid_base(uint8_t base) {
  return base == CONV_BASE_2 || base == CONV_BASE_8 || base == CONV_BASE_10 ||
         base == CONV_BASE_16;
}

/*
 * Convert an ASCII digit to its numeric value
 *
 * Returns -1 if the character is not a valid hexadecimal digit
 */
static int32_t conv_char_to_digit(char c) {
  if (isdigit((unsigned char)c))
    return c - '0';

  if (islower((unsigned char)c))
    return c - 'a' + 10;

  if (isupper((unsigned char)c))
    return c - 'A' + 10;

  return -1;
}

static char conv_digit_to_char(uint8_t digit) {
  ASSERT(digit < 16);
  return digit < 10 ? (char)('0' + digit) : (char)('A' + digit - 10);
}

static size_t conv_format_unsigned_common(uint64_t value, char *str,
                                          uint8_t base) {
  ASSERT(str != NULL);
  ASSERT(conv_valid_base(base));

  size_t len = 0;

  do {
    uint8_t digit = (uint8_t)(value % base);
    value /= base;
    str[len++] = conv_digit_to_char(digit);
  } while (value != 0);

  str[len] = '\0';
  strrev(str);

  return len;
}

static int32_t conv_parse_unsigned_common(const char *str, uint8_t base,
                                          uint64_t limit, uint64_t *result) {
  if (!str || !result || !conv_valid_base(base) || *str == '\0')
    return CONV_EINVAL;

  uint64_t value = 0;

  while (*str != '\0') {
    int32_t digit = conv_char_to_digit(*str);

    if (digit < 0 || (uint8_t)digit >= base)
      return CONV_EINVAL;

    if (value > (limit - (uint64_t)digit) / base)
      return CONV_ERANGE;

    value = value * base + (uint64_t)digit;
    str++;
  }

  *result = value;
  return 0;
}

static int32_t conv_signed_to_str(int64_t value, char *str, size_t size,
                                  uint8_t base) {
  if (!str || !conv_valid_base(base))
    return CONV_EINVAL;

  if (size == 0)
    return CONV_ERANGE;

  bool negative = (value < 0) && (base == CONV_BASE_10);
  uint64_t magnitude = (uint64_t)value;

  if (negative)
    magnitude = 0ULL - magnitude;

  char tmp[CONV_MAX_CHARS_64_BASE_2];
  size_t len = conv_format_unsigned_common(magnitude, tmp, base);

  size_t required = len + (negative ? 1 : 0) + 1;
  if (size < required) {
    str[0] = '\0';
    return CONV_ERANGE;
  }

  size_t pos = 0;
  if (negative)
    str[pos++] = '-';

  memcpy(str + pos, tmp, len);
  str[pos + len] = '\0';

  return (int32_t)(pos + len);
}

static int32_t conv_unsigned_to_str(uint64_t value, char *str, size_t size,
                                    uint8_t base) {
  if (!str || !conv_valid_base(base))
    return CONV_EINVAL;

  if (size == 0)
    return CONV_ERANGE;

  char tmp[CONV_MAX_CHARS_64_BASE_2];
  size_t len = conv_format_unsigned_common(value, tmp, base);

  if (size < len + 1) {
    str[0] = '\0';
    return CONV_ERANGE;
  }

  memcpy(str, tmp, len + 1);
  return (int32_t)len;
}

static int32_t conv_parse_signed_common(const char *str, uint8_t base,
                                        uint64_t pos_limit, uint64_t neg_limit,
                                        int64_t *out) {
  if (!str || !out || !conv_valid_base(base))
    return CONV_EINVAL;

  bool negative = false;
  if (*str == '-' || *str == '+') {
    negative = (*str == '-');
    str++;
  }

  if (*str == '\0')
    return CONV_EINVAL;

  uint64_t limit = negative ? neg_limit : pos_limit;
  uint64_t magnitude = 0;
  int32_t err = conv_parse_unsigned_common(str, base, limit, &magnitude);

  if (err < 0)
    return err;

  if (negative) {
    if (magnitude == neg_limit && neg_limit == (uint64_t)INT64_MAX + 1ULL)
      *out = INT64_MIN;
    else
      *out = -(int64_t)magnitude;
  } else {
    *out = (int64_t)magnitude;
  }

  return 0;
}

/* --- 32-bit API --- */

int32_t conv_utoa32(uint32_t value, char *str, size_t size, uint8_t base) {
  return conv_unsigned_to_str((uint64_t)value, str, size, base);
}

int32_t conv_itoa32(int32_t value, char *str, size_t size, uint8_t base) {
  return conv_signed_to_str((int64_t)value, str, size, base);
}

int32_t conv_atou32(const char *str, uint8_t base, uint32_t *result) {
  if (!result)
    return CONV_EINVAL;

  uint64_t tmp = 0;
  int32_t err = conv_parse_unsigned_common(str, base, UINT32_MAX, &tmp);
  if (err < 0)
    return err;

  *result = (uint32_t)tmp;
  return 0;
}

int32_t conv_atoi32(const char *str, uint8_t base, int32_t *result) {
  if (!result)
    return CONV_EINVAL;

  int64_t tmp = 0;
  int32_t err = conv_parse_signed_common(str, base, (uint64_t)INT32_MAX,
                                         (uint64_t)INT32_MAX + 1ULL, &tmp);
  if (err < 0)
    return err;

  *result = (int32_t)tmp;
  return 0;
}

/* --- 64-bit API --- */

int32_t conv_utoa64(uint64_t value, char *str, size_t size, uint8_t base) {
  return conv_unsigned_to_str(value, str, size, base);
}

int32_t conv_itoa64(int64_t value, char *str, size_t size, uint8_t base) {
  return conv_signed_to_str(value, str, size, base);
}

int32_t conv_atou64(const char *str, uint8_t base, uint64_t *result) {
  return conv_parse_unsigned_common(str, base, UINT64_MAX, result);
}

int32_t conv_atoi64(const char *str, uint8_t base, int64_t *result) {
  return conv_parse_signed_common(str, base, (uint64_t)INT64_MAX,
                                  (uint64_t)INT64_MAX + 1ULL, result);
}