#ifndef ASM_X86_INTERRUPTS_NMI_H
#define ASM_X86_INTERRUPTS_NMI_H

#include <asm/interrupts/frame.h>

/**
 * @brief x86 Non-Maskable Interrupt handler
 */
void x86_nmi_handler(struct x86_interrupt_frame *frame);

#endif