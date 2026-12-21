/*
 * Build Configuration:
 *  CONFIG_STACKTRACE
 */

#include <arch/stacktrace.h>
#include <kernel/stacktrace.h>
#include <kernel/symbols.h>
#include <log/printk.h>

void stacktrace_print(size_t max_frames) {
  struct arch_stacktrace trace;
  uintptr_t ip;

  arch_stacktrace_init(&trace);

  pr_debug("Stack trace:");

  arch_stacktrace_for_each(&trace, &ip, max_frames) {
    pr_debug("\t%p %s", (void *)ip, kernel_symbol_lookup(ip - 1)->symbol);
  }
}