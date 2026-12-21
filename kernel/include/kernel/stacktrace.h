#ifndef KERNEL_STACKTRACE_H
#define KERNEL_STACKTRACE_H

#include <base/stddef.h>
#include <base/stdint.h>

void stacktrace_print(size_t max_frames);

#endif