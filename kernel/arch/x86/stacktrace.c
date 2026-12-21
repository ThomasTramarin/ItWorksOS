#include <arch/stacktrace.h>
#include <asm/interrupts/isr.h>
#include <base/compiler.h>
#include <base/stdint.h>

void __noinline arch_stacktrace_init(struct arch_stacktrace *trace) {
  uintptr_t ebp;

  __asm__ volatile("movl %%ebp, %0" : "=r"(ebp));

  uintptr_t *frame = (uintptr_t *)ebp;
  trace->frame_pointer = frame[0];

  trace->stop_frame = x86_isr_current_frame_pointer();
}

bool arch_stacktrace_next(struct arch_stacktrace *trace,
                          uintptr_t *instruction_pointer) {
  uintptr_t ebp = trace->frame_pointer;

  /*
   * Stop conditions:
   *  EBP = 0 (set by _start before calling main)
   *  EBP = stop_frame (interrupt boundary)
   */
  if (ebp == 0 || ebp == trace->stop_frame)
    return false;

  uintptr_t *frame = (uintptr_t *)ebp;

  uintptr_t previous_ebp = frame[0];
  uintptr_t ret_addr = frame[1];

  if (ret_addr == 0)
    return false;

  /* Older frames must be at higher addresses */
  if (previous_ebp != 0 && previous_ebp <= ebp)
    return false;

  *instruction_pointer = ret_addr;
  trace->frame_pointer = previous_ebp;

  return true;
}