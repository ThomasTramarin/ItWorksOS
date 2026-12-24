#ifndef KLIB_MATH_H
#define KLIB_MATH_H

#include <base/stdbool.h>
#include <base/stdint.h>

/* Absolute value */
static inline uint32_t abs_i32(int32_t value) {
  uint32_t uvalue = (uint32_t)value;
  return (value < 0) ? -uvalue : uvalue;
}

static inline uint64_t abs_i64(int64_t value) {
  uint64_t uvalue = (uint64_t)value;
  return (value < 0) ? -uvalue : uvalue;
}

/* Minimum */
static inline int32_t min_i32(int32_t a, int32_t b) { return (a < b) ? a : b; }

static inline int64_t min_i64(int64_t a, int64_t b) { return (a < b) ? a : b; }

/* Maximum */
static inline int32_t max_i32(int32_t a, int32_t b) { return (a > b) ? a : b; }

static inline int64_t max_i64(int64_t a, int64_t b) { return (a > b) ? a : b; }

/* Clamp */
static inline int32_t clamp_i32(int32_t value, int32_t min, int32_t max) {
  return min_i32(max_i32(value, min), max);
}

static inline int32_t clamp_i64(int32_t value, int32_t min, int32_t max) {
  return min_i64(max_i64(value, min), max);
}

/*
 * Sign
 *
 * -1 if value < 0
 * 0 if value = 0
 * 1 if value > 0
 */
static inline int32_t sign_i32(int32_t value) {
  return (value > 0) - (value < 0);
}

static inline int32_t sign_i64(int32_t value) {
  return (value > 0) - (value < 0);
}

/*
 * Returns true if value is a power of two.
 *
 * A power of two has exactly one bit set.
 * Zero is not a power of two.
 */
static inline bool is_power_of_two_u32(uint32_t value) {
  return value != 0 && (value & (value - 1)) == 0;
}

static inline bool is_power_of_two_u64(uint64_t value) {
  return value != 0 && (value & (value - 1)) == 0;
}

#endif
