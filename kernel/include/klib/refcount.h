#ifndef KLIB_REFCOUNT_H
#define KLIB_REFCOUNT_H

/**
 * @file refcount.h
 * @brief Reference counting implementation
 */

#include <base/stdbool.h>
#include <base/stddef.h>
#include <base/stdint.h>
#include <kernel/debug.h>

struct refcount;
typedef void (*rc_free_fn)(struct refcount *rc);

struct refcount {
  uint32_t count;
  rc_free_fn free;
};

/**
 * @brief Initialize a refcount
 *
 * This function must be called to set up a valid refcount structure
 *
 * @param rc
 * @param func
 */
static inline void rc_init(struct refcount *rc, rc_free_fn func) {
  ASSERT(rc != NULL);
  ASSERT(func != NULL);

  rc->count = 1;
  rc->free = func;
}

/**
 * @brief Acquire a reference
 *
 * The function increments the reference count.
 *
 * @param rc
 */
static inline void rc_inc(struct refcount *rc) {
  ASSERT(rc != NULL);
  ASSERT(rc->count >= 1);

  rc->count++;
}

/**
 * @brief Decrement the reference count
 *
 * @return true if the reference count reached zero
 *
 * Does not invoke the free callback.
 *
 * @param rc
 */
static inline bool rc_dec_and_test(struct refcount *rc) {
  ASSERT(rc != NULL);
  ASSERT(rc->count >= 1);

  return --rc->count == 0;
}

/**
 * @brief Invoke the free callback
 *
 * The reference count must already be zero.
 *
 * @param rc
 */
static inline void rc_free(struct refcount *rc) {
  ASSERT(rc != NULL);
  ASSERT(rc->count == 0);
  ASSERT(rc->free != NULL);

  rc->free(rc);
}

/**
 * @brief Release a reference
 *
 * Decrements the reference count and calls rc->free()
 * if the count becomes zero.
 *
 * @param rc
 */
static inline void rc_dec(struct refcount *rc) {
  if (rc_dec_and_test(rc))
    rc_free(rc);
}

#endif