
#include <base/sections.h>
#include <device/platform.h>
#include <device/resource.h>
#include <drivers/irqchip/i8259.h>
#include <kernel/initcall.h>

#define IDE_PRIMARY_CMD_BASE 0x1F0
#define IDE_PRIMARY_CTRL_BASE 0x3F6

#define IDE_SECONDARY_CMD_BASE 0x170
#define IDE_SECONDARY_CTRL_BASE 0x376

#define IDE_PRIMARY_IRQ 14
#define IDE_SECONDARY_IRQ 15

/**
 * @brief Legacy IDE controller
 *
 */

static struct resource ide_resources[] = {
    /* Primary channel */
    RESOURCE_PORT(IDE_PRIMARY_CMD_BASE, IDE_PRIMARY_CMD_BASE + 7),
    RESOURCE_PORT(IDE_PRIMARY_CTRL_BASE, IDE_PRIMARY_CTRL_BASE),

    RESOURCE_IRQ(IDE_PRIMARY_IRQ, NULL),

    /* Secondary channel */
    RESOURCE_PORT(IDE_SECONDARY_CMD_BASE, IDE_SECONDARY_CMD_BASE + 7),
    RESOURCE_PORT(IDE_SECONDARY_CTRL_BASE, IDE_SECONDARY_CTRL_BASE),

    RESOURCE_IRQ(IDE_SECONDARY_IRQ, NULL),
};

static struct platform_device ide_device = {
    .dev =
        {
            .obj =
                {
                    .name = "ide",
                },
            .type = "ide",
        },
    .resources = ide_resources,
    .resource_count = sizeof(ide_resources) / sizeof(ide_resources[0]),
};

static int32_t __init ide_device_init(void) {
  struct irq_map *pic_map = i8259_get_map();

  ide_resources[2].irq.map = pic_map;
  ide_resources[5].irq.map = pic_map;

  return platform_device_register(&ide_device, NULL);
}

INITCALL(INIT_DEVDRV, ide_device_init);