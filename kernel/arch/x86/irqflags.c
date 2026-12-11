#include <arch/irqflags.h>
#include <asm/cpu/flags.h>
#include <base/bit.h>

void arch_local_irq_enable(void) { x86_sti(); }

void arch_local_irq_disable(void) { x86_cli(); }

bool arch_local_irqs_enabled(void) { return x86_interrupts_enabled(); }

arch_irqflags_t arch_local_irq_save(void) {
  arch_irqflags_t flags = x86_eflags_read();
  x86_cli();
  return flags;
}

void arch_local_irq_restore(arch_irqflags_t flags) { x86_eflags_write(flags); }