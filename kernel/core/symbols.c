/*
 * Build Configuration:
 *  CONFIG_KERNEL_SYMBOLS
 */

#include <kernel/symbols.h>

/*
 * TODO:
 *  - Store symbol sizes
 *  - Reject addresses outside the kernel executable sections (.text,
 * .init.text)
 */
const struct kernel_symbol *kernel_symbol_lookup(uintptr_t address) {
  size_t low = 0;
  size_t high = kernel_symbols_count;

  while (low < high) {
    size_t mid = low + (high - low) / 2;

    if (kernel_symbols[mid].address <= address) {
      low = mid + 1;
    } else {
      high = mid;
    }
  }

  if (low == 0)
    return NULL;

  return &kernel_symbols[low - 1];
}