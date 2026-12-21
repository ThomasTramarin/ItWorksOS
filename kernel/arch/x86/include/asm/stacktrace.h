#ifndef ASM_X86_STACKTRACE_H
#define ASM_X86_STACKTRACE_H

#include <base/stdbool.h>
#include <base/stddef.h>

struct arch_stacktrace {
  uintptr_t frame_pointer;

  /* Optional frame at which unwinding must stop */
  uintptr_t stop_frame;
};

#endif