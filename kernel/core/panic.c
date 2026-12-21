#include <arch/cpu.h>
#include <arch/irqflags.h>
#include <base/compiler.h>
#include <base/stdarg.h>
#include <base/stdbool.h>
#include <kernel/panic.h>
#include <kernel/stacktrace.h>
#include <log/printk.h>

static bool panicking = false;

void __noreturn panic(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  vpanic(fmt, args);
}

void __noreturn vpanic(const char *fmt, va_list args) {
  arch_local_irq_disable();

  if (panicking) {
    goto halt;
  }
  panicking = true;

  pr_fatal("Kernel panicked");

#ifdef CONFIG_STACKTRACE
  stacktrace_print(32);
#endif

  vprintk(LOG_FATAL, fmt, args);

  // TODO: dump registers

halt:
  pr_fatal("System halted");
  while (1) {
    arch_cpu_halt();
  }
}