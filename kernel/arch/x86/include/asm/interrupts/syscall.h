#ifndef ASM_X86_INTERRUPTS_SYSCALL_H
#define ASM_X86_INTERRUPTS_SYSCALL_H

#include <asm/interrupts/frame.h>

void x86_syscall_handler(struct x86_interrupt_frame *frame);

#endif