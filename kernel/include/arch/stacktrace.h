#ifndef ARCH_STACKTRACE_H
#define ARCH_STACKTRACE_H

#include <asm/stacktrace.h>
#include <base/stdbool.h>

struct arch_stacktrace;

void arch_stacktrace_init(struct arch_stacktrace *trace);

bool arch_stacktrace_next(struct arch_stacktrace *trace,
                          uintptr_t *instruction_pointer);

#define arch_stacktrace_for_each(trace, ptr, max)                              \
  for (size_t _i = 0; _i < (max) && arch_stacktrace_next((trace), (ptr)); _i++)
#endif