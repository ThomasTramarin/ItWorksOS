#ifndef KERNEL_SYMBOLS_H
#define KERNEL_SYMBOLS_H

#include <base/stddef.h>
#include <base/stdint.h>

struct kernel_symbol {
  uintptr_t address;
  const char *symbol;
};

extern const struct kernel_symbol kernel_symbols[];
extern const size_t kernel_symbols_count;

const struct kernel_symbol *kernel_symbol_lookup(uintptr_t address);

#endif