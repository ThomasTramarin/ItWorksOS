#include <asm/cpu/gdt.h>
#include <asm/interrupts/exception.h>
#include <asm/interrupts/frame.h>
#include <asm/interrupts/idt.h>
#include <asm/interrupts/irq.h>
#include <asm/interrupts/isr.h>
#include <asm/interrupts/nmi.h>
#include <asm/interrupts/pic.h>
#include <asm/interrupts/syscall.h>
#include <base/sections.h>

extern void *x86_isr_stub_table[X86_IDT_ENTRIES];

struct x86_isr_context {
  struct x86_isr_context *prev;
  struct x86_interrupt_frame *frame;
  uintptr_t frame_pointer;
};

static struct x86_isr_context *current_isr_ctx;

uintptr_t x86_isr_current_frame_pointer(void) {
  if (!current_isr_ctx)
    return 0;

  return current_isr_ctx->frame_pointer;
}

void __init x86_isr_init(void) {

  struct x86_idt_gate gate = {
      .selector = X86_GDT_SELECTOR_KERN_CODE,
  };

  for (int i = 0; i < X86_IDT_ENTRIES; i++) {

    // exceptions
    if (i < 32) {

      uint8_t type = X86_IDT_GATE_INT_32;

      switch (i) {

      case 1: // #DB Debug Exception
      case 3: // #BP Breakpoint
      case 4: // #OF Overflow
        type = X86_IDT_GATE_TRAP_32;
        break;

      default:
        type = X86_IDT_GATE_INT_32;
        break;
      }

      gate.flags = X86_IDT_FLAG_BUILD(X86_IDT_DPL_RING0, type);

    } else if (i == 0x80) {

      // syscall
      gate.flags = X86_IDT_FLAG_BUILD(X86_IDT_DPL_RING3, X86_IDT_GATE_TRAP_32);

    } else {

      // hardware IRQ
      gate.flags = X86_IDT_FLAG_BUILD(X86_IDT_DPL_RING0, X86_IDT_GATE_INT_32);
    }

    gate.handler = (uintptr_t)x86_isr_stub_table[i];
    x86_idt_set_gate(i, &gate);
  }
}

void __attribute__((cdecl)) x86_isr_handler(struct x86_interrupt_frame *frame) {

  struct x86_isr_context context = {.prev = current_isr_ctx, .frame = frame};

  __asm__ volatile("movl %%ebp, %0" : "=r"(context.frame_pointer));

  current_isr_ctx = &context;

  uint8_t vector = frame->int_no;

  if (vector == 2) {
    x86_nmi_handler(frame);
  } else if (vector == 0x80) {
    x86_syscall_handler(frame);
  } else if (vector < 32) {
    x86_exception_handler(frame);
  } else {
    x86_irq_handler(frame);
  }

  x86_irq_handler(frame);

  current_isr_ctx = context.prev;
}