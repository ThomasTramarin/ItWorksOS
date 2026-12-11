#ifndef ASM_X86_MM_H
#define ASM_X86_MM_H

#include <base/stddef.h>

/*
 * x86 arch_vm_space implementation
 */
struct arch_vm_space {
  /**
   * @brief Page Directory phisical address
   *
   */
  paddr_t pd_phys;
};

#endif