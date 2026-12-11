#ifndef ASM_X86_IO_H
#define ASM_X86_IO_H

#include <base/stdint.h>

/* x86 port I/O (instructions 'in' and 'out') interface */

static inline uint8_t x86_inb(uint16_t port) {
  uint8_t value;
  __asm__ __volatile__("inb %1, %0"
                       : "=a"(value) /* %0: output 'value' in AL */
                       : "Nd"(port)  /* %1: input 'port' in DX (or imm8) */
  );
  return value;
}
static inline uint16_t x86_inw(uint16_t port) {
  uint16_t value;
  __asm__ __volatile__("inw %1, %0"
                       : "=a"(value) /* %0: output 'value' in AX */
                       : "Nd"(port)  /* %1: input 'port' in DX (or imm8) */
  );
  return value;
}
static inline uint32_t x86_inl(uint16_t port) {
  uint32_t value;
  __asm__ __volatile__("inl %1, %0"
                       : "=a"(value) /* %0: output 'value' in EAX */
                       : "Nd"(port)  /* %1: input 'port' in DX (or imm8) */
  );
  return value;
}

static inline void x86_outb(uint16_t port, uint8_t value) {
  __asm__ __volatile__("outb %0, %1"
                       :             /* no output */
                       : "a"(value), /* %0: input 'value' in AL */
                         "Nd"(port)  /* %1: input 'port' in DX (or imm8) */
  );
}
static inline void x86_outw(uint16_t port, uint16_t value) {
  __asm__ __volatile__("outw %0, %1"
                       :             /* no output */
                       : "a"(value), /* %0: input 'value' in AX */
                         "Nd"(port)  /* %1: input 'port' in DX (or imm8) */
  );
}
static inline void x86_outl(uint16_t port, uint32_t value) {
  __asm__ __volatile__("outl %0, %1"
                       :             /* no output */
                       : "a"(value), /* %0: input 'value' in EAX */
                         "Nd"(port)  /* %1: input 'port' in DX (or imm8) */
  );
}

#endif