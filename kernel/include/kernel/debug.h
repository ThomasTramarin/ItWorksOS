#ifndef KERNEL_DEBUG_H
#define KERNEL_DEBUG_H

#include <config.h>
#include <kernel/panic.h>

#ifdef CONFIG_DEBUG

#define ASSERT(expr)                                                           \
  do {                                                                         \
    if (!(expr))                                                               \
      panic("Assertion failed: [%s] (%s:%d)", #expr, __FILE__, __LINE__);      \
  } while (0)

#else
#define ASSERT(expr) ((void)0)
#endif

#endif