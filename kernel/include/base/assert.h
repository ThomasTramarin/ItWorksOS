#ifndef BASE_ASSERT_H
#define BASE_ASSERT_H

/* Compile-time assertion */
#define STATIC_ASSERT(expr, msg) _Static_assert((expr), msg)

#endif