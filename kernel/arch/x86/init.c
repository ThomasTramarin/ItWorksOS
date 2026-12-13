#include <arch/init.h>
#include <asm/cpu/control.h>
#include <asm/cpu/cpuid.h>
#include <asm/cpu/flags.h>
#include <asm/cpu/gdt.h>
#include <asm/cpu/tss.h>
#include <asm/interrupts/idt.h>
#include <asm/interrupts/isr.h>
#include <base/bit.h>
#include <base/sections.h>
#include <kernel/panic.h>
#include <log/printk.h>

void __init arch_init(void) {
  x86_cli(); // disable interrupts
  x86_cld(); // clear direction flag

  if (!x86_cpu_detect()) {
    panic("CPUID is not supported");
  }

  /*
   * Enable WP bit
   * This prevents the kernel from writing on read-only pages.
   * Kernel-mode writes to read-only pages will generate #PF
   */
  uint32_t cr0 = x86_cr0_read();
  MASK_SET(cr0, X86_CR0_WP);
  x86_cr0_write(cr0);
  pr_debug("cr0: 0x%x", x86_cr0_read());

  x86_tss_init();
  x86_gdt_init();
  x86_idt_init();
  x86_isr_init();

  x86_idt_load();
}