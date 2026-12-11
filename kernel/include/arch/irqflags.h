#ifndef ARCH_IRQFLAGS_H
#define ARCH_IRQFLAGS_H

#include <asm/irqflags.h>
#include <base/stdbool.h>

void arch_local_irq_enable(void);
void arch_local_irq_disable(void);
bool arch_local_irqs_enabled(void);

/**
 * @brief Disable local interrupts and save the previous interrupt flags
 *
 * @return The previous interrupt flags
 */
arch_irqflags_t arch_local_irq_save(void);

/**
 * @brief Restore the previously saved interrupt flags
 *
 * @param flags The value returned by arch_local_irq_save()
 */
void arch_local_irq_restore(arch_irqflags_t flags);

#endif