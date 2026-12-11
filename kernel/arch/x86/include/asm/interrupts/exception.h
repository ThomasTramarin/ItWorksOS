#ifndef ASM_X86_INTERRUPTS_EXCEPTION_H
#define ASM_X86_INTERRUPTS_EXCEPTION_H

#include <asm/interrupts/frame.h>
#include <base/stdint.h>

void x86_exception_handler(struct x86_interrupt_frame *frame);

#endif