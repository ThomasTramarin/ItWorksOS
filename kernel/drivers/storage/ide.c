#include <arch/port.h>
#include <base/bit.h>
#include <base/sections.h>
#include <base/stddef.h>
#include <block/block.h>
#include <block/block_device.h>
#include <device/platform.h>
#include <device/resource.h>
#include <irq/irq.h>
#include <irq/map.h>
#include <kernel/error.h>
#include <kernel/initcall.h>
#include <klib/memory.h>
#include <log/printk.h>
#include <mm/kheap.h>

/**
 * @brief Driver for legacy IDE controller (port-mapped I/O)
 *
 * IDE has two channels:
 *  Primary
 *  Secondary
 *
 * Each channel supports up to 2 devices, a master and a slave. Devices sharing
 * the same channel share its command and control registers.
 *
 * Ports used (x86):
 *  Primary Channel:
 *    CMD Block:  0x1F0 - 0x1F7
 *    CTRL Block: 0x3F6
 *    IRQ (PIC):  14
 *
 *  Secondary Channel:
 *    CMD Block:  0x170 - 0x177
 *    CTRL Block: 0x376
 *    IRQ (PIC):  15
 *
 * Command Block Registers (offsets):
 *    +0  Data (16-bit)
 *    +1  Error / Features
 *    +2  Sector Count
 *    +3  LBA Low
 *    +4  LBA Mid
 *    +5  LBA High
 *    +6  Drive / Head
 *    +7  Status / Command
 *
 *
 * Current Driver implementation:
 *  - PIO (Programmed Input/Output)
 *  - Polling
 *  - LBA28 addressing
 *  - ATA devices only
 *
 */

/* Command Block Registers */
#define REG_DATA_OFF 0
#define REG_ERR_FEAT_OFF 1
#define REG_SECTOR_COUNT_OFF 2
#define REG_LBA_LOW_OFF 3
#define REG_LBA_MID_OFF 4
#define REG_LBA_HIGH_OFF 5
#define REG_DRIVE_HEAD_OFF 6
#define REG_STATUS_CMD_OFF 7

/*
 * Commands to select master/slave devices
 * The value is written into Drive/Head register of the selected channel
 * After the drive is selected, call the ide_delay_400ns function
 */
#define CMD_SELECT_MASTER 0xA0
#define CMD_SELECT_SLAVE 0xB0

/*
 * Written into STATUS/CMD register
 */
#define ATA_CMD_READ_SECTORS 0x20

#define ATA_CMD_IDENTIFY 0xEC
#define ATA_IDENTIFY_BUF_WORDS 256

/* IDENTIFY buffer offsets */
#define ATA_IDENTIFY_CAPABILITIES 49
#define ATA_IDENTIFY_CAP_LBA BIT(9)

#define ATA_IDENTIFY_LBA28_SECTORS_LOW 60
#define ATA_IDENTIFY_LBA28_SECTORS_HIGH 61

/* Status Register */
#define STATUS_REG_ERR BIT(0)
#define STATUS_REG_IDX BIT(1)
#define STATUS_REG_CORR BIT(2)
#define STATUS_REG_DRQ BIT(3)
#define STATUS_REG_SRV BIT(4)
#define STATUS_REG_DF BIT(5)
#define STATUS_REG_RDY BIT(6)
#define STATUS_REG_BSY BIT(7)

#define IDE_POLL_LIMIT 1000000

#define IDE_DRIVE_MASTER 0
#define IDE_DRIVE_SLAVE 1

struct ide_device {
  struct block_device block;

  struct ide_channel *channel;

  /* IDE_DRIVE_* */
  uint8_t drive;

  uint16_t identify_data[256];
};

struct ide_channel {
  uint16_t cmd_base;
  uint16_t ctrl_base;

  irq_t irq;

  struct ide_device *devices[2];
};

struct ide_controller {
  struct ide_channel channels[2];
};

struct ide_priv {
  struct ide_controller controller;
};

/* Device names:
 *    ata0 (primary channel, master drive)
 *    ata1 (primary channel, slave drive)
 *    ata2 (secondary channel, master drive)
 *    ata3 (secondary channel, slave drive)
 */
static const char *const ide_device_names[2][2] = {{"ata0", "ata1"},
                                                   {"ata2", "ata3"}};

/*
 * ATA specification requires a delay of 400ns after device selection
 */
static void ide_delay_400ns(struct ide_channel *channel) {

  for (int i = 0; i < 15; i++) {
    arch_port_read8(channel->ctrl_base);
  }
}

/*
 * Wait until the device clears BSY.
 *
 * Returns:
 *  KERR_OK       Device is not busy
 * -KERR_NODEV    No device detected
 * -KERR_TIMEOUT  Timeout
 */
static int32_t ide_wait_not_busy(struct ide_channel *channel) {
  uint16_t status_port = channel->cmd_base + REG_STATUS_CMD_OFF;

  for (uint32_t i = 0; i < IDE_POLL_LIMIT; i++) {
    uint8_t status = arch_port_read8(status_port);

    if (status == 0 || status == 0xFF)
      return -KERR_NODEV;

    if (!(status & STATUS_REG_BSY))
      return KERR_OK;
  }

  pr_err("ide: timeout waiting for BSY to clear");

  return -KERR_TIMEOUT;
}

/*
 * Wait until the device has data available.
 *
 * Returns:
 *  KERR_OK       Data is available
 * -KERR_NODEV    No device detected
 * -KERR_IO       Device reported an error
 * -KERR_TIMEOUT  Timeout
 */
static int32_t ide_wait_drq(struct ide_channel *channel) {
  uint16_t status_port = channel->cmd_base + REG_STATUS_CMD_OFF;

  for (uint32_t i = 0; i < IDE_POLL_LIMIT; i++) {
    uint8_t status = arch_port_read8(status_port);

    if (status == 0 || status == 0xFF)
      return -KERR_NODEV;

    if (status & STATUS_REG_BSY)
      continue;

    if (status & (STATUS_REG_ERR | STATUS_REG_DF)) {
      pr_err("ide: device error, status=0x%x", status);
      return -KERR_IO;
    }

    if (status & STATUS_REG_DRQ)
      return KERR_OK;
  }

  pr_err("ide: timeout waiting for DRQ");

  return -KERR_TIMEOUT;
}

/* Functions to retrieve information from the identify data block */

static bool ide_supports_lba28(struct ide_device *dev) {
  return (dev->identify_data[ATA_IDENTIFY_CAPABILITIES] &
          ATA_IDENTIFY_CAP_LBA) != 0;
}
static uint32_t ide_get_lba28_sector_count(struct ide_device *dev) {
  uint32_t low = dev->identify_data[ATA_IDENTIFY_LBA28_SECTORS_LOW];
  uint32_t high = dev->identify_data[ATA_IDENTIFY_LBA28_SECTORS_HIGH];

  return low | (high << 16);
}

static int32_t ide_read(struct block_device *block, uint64_t lba, size_t count,
                        void *buffer) {
  if (!block || !buffer || count == 0)
    return -KERR_INVAL;

  struct ide_device *dev = (struct ide_device *)block;
  struct ide_channel *channel = dev->channel;

  if (!channel)
    return -KERR_INVAL;

  uint32_t sector_size = block->sector_size;
  uint64_t sector_count = block->sector_count;

  /*
   * This implementation assumes 512-byte ATA sectors
   * IDENTIFY DEVICE can report different logical sector sizes
   */
  if (sector_size != 512)
    return -KERR_NOSUP;

  /*
   * Validate the requested range
   */
  if (lba >= sector_count || count > sector_count - lba)
    return -KERR_INVAL;

  /*
   * LBA28 addresses at most 2^28 sectors
   */
  if (lba > 0x0FFFFFFF || count > 0x10000000ULL - lba)
    return -KERR_INVAL;

  uint8_t *dst = buffer;

  /*
   * ATA READ SECTORS uses an 8-bit sector count
   *
   * A value of zero means 256 sectors, but we deliberately
   * split requests into chunks of at most 255 sectors
   */
  while (count > 0) {
    uint8_t sectors = count > 255 ? 255 : (uint8_t)count;

    uint16_t cmd_base = channel->cmd_base;

    /*
     * Wait for the channel to become idle before programming
     * its command registers
     */
    KERR_TRY(ide_wait_not_busy(channel));

    /*
     * Select the drive and enable LBA28 addressing
     *
     * Bits 27:24 of the LBA are stored in Drive/Head
     * Bit 4 selects master/slave
     */
    uint8_t drive_head = 0xE0 | (dev->drive << 4) | ((lba >> 24) & 0x0F);

    arch_port_write8(cmd_base + REG_DRIVE_HEAD_OFF, drive_head);
    ide_delay_400ns(channel);

    /*
     * Program the sector count and the lower 24 bits of LBA
     */
    arch_port_write8(cmd_base + REG_SECTOR_COUNT_OFF, sectors);
    arch_port_write8(cmd_base + REG_LBA_LOW_OFF, lba & 0xFF);
    arch_port_write8(cmd_base + REG_LBA_MID_OFF, (lba >> 8) & 0xFF);
    arch_port_write8(cmd_base + REG_LBA_HIGH_OFF, (lba >> 16) & 0xFF);

    /*
     * Start the command
     */
    arch_port_write8(cmd_base + REG_STATUS_CMD_OFF, ATA_CMD_READ_SECTORS);

    /*
     * PIO transfers one sector at a time
     */
    for (uint32_t i = 0; i < sectors; i++) {
      KERR_TRY(ide_wait_drq(channel));

      /*
       * Each ATA sector contains 256 words (512 bytes)
       */
      for (uint32_t j = 0; j < 256; j++) {
        uint16_t word = arch_port_read16(cmd_base + REG_DATA_OFF);

        /*
         * memcpy avoids potential unaligned uint16_t accesses
         * x86 is little-endian, matching ATA data words
         */
        memcpy(dst, &word, sizeof(word));
        dst += sizeof(word);
      }
    }

    /*
     * Wait for the command to finish and check its final status
     */
    KERR_TRY(ide_wait_not_busy(channel));

    uint8_t status = arch_port_read8(cmd_base + REG_STATUS_CMD_OFF);

    if (status & (STATUS_REG_ERR | STATUS_REG_DF)) {
      pr_err("ide: read failed, status=0x%x", status);
      return -KERR_IO;
    }

    lba += sectors;
    count -= sectors;
  }

  return KERR_OK;
}

static const struct block_device_ops ide_block_device_ops = {
    .read = ide_read,
};

/*
 * Process to identify a device:
 *  - Select the master or slave device (CMD_SELECT_*)
 *  - Set REG_SECTOR_COUNT, REG_LBA_LOW, REG_LBA_MID, REG_LBA_HIGH to 0
 *  - Write the ATA_CMD_IDENTIFY command into REG_STATUS_CMD
 *  - Read REG_STATUS_CMD, if it is 0, the drive doesn't exist
 *  - If non-zero:
 *      Read REG_STATUS_CMD until the BSY bit is 0
 *  - Check REG_LBA_MID and REG_LBA_HIGH ports.
 *      If they are non-zero, the drive is not ATA.
 *      Otherwise pooling until DRQ bit is set or ERR bit is set.
 *  - If ERR is clear, read 256 words from Data port.
 *
 * The function creates a new ide_device if it exists, and `out` points to it
 * (if KERR_OK is returned)
 */
static int32_t ide_identify_device(struct ide_channel *channel,
                                   struct ide_device **out, uint8_t drive,
                                   const char *name) {

  if (!out || !channel ||
      !(drive == IDE_DRIVE_MASTER || drive == IDE_DRIVE_SLAVE))
    return -KERR_INVAL;

  *out = NULL;

  uint16_t cmd_base = channel->cmd_base;
  uint8_t select_dev =
      (drive == IDE_DRIVE_MASTER) ? CMD_SELECT_MASTER : CMD_SELECT_SLAVE;

  KERR_TRY(ide_wait_not_busy(channel));

  arch_port_write8(cmd_base + REG_DRIVE_HEAD_OFF, select_dev);
  ide_delay_400ns(channel);

  arch_port_write8(cmd_base + REG_SECTOR_COUNT_OFF, 0);
  arch_port_write8(cmd_base + REG_LBA_LOW_OFF, 0);
  arch_port_write8(cmd_base + REG_LBA_MID_OFF, 0);
  arch_port_write8(cmd_base + REG_LBA_HIGH_OFF, 0);

  arch_port_write8(cmd_base + REG_STATUS_CMD_OFF, ATA_CMD_IDENTIFY);
  uint8_t status = arch_port_read8(cmd_base + REG_STATUS_CMD_OFF);

  if (status == 0 || status == 0xFF) {
    return -KERR_NODEV;
  }

  KERR_TRY(ide_wait_not_busy(channel));

  uint8_t mid = arch_port_read8(cmd_base + REG_LBA_MID_OFF);
  uint8_t high = arch_port_read8(cmd_base + REG_LBA_HIGH_OFF);

  if (mid != 0 || high != 0) {
    return -KERR_NOSUP;
  }

  KERR_TRY(ide_wait_drq(channel));

  struct ide_device *dev = kzalloc(sizeof(struct ide_device));
  if (KERR_PTR_IS_ERR(dev))
    return KERR_PTR_ERR(dev);

  dev->drive = drive;
  dev->channel = channel;

  // Read IDENTIFY data
  for (int i = 0; i < ATA_IDENTIFY_BUF_WORDS; i++) {
    dev->identify_data[i] = arch_port_read16(cmd_base + REG_DATA_OFF);
  }

  // check LBA28 support
  if (!ide_supports_lba28(dev)) {
    pr_err("ide: %s does not support LBA28", name);
    kfree(dev);
    return -KERR_NOSUP;
  }

  // retrieve device capacity
  uint32_t sector_count = ide_get_lba28_sector_count(dev);

  if (sector_count == 0) {
    pr_err("ide: %s reports zero sectors", name);
    kfree(dev);
    return -KERR_NOSUP;
  }

  // initialize generic block device information
  int32_t ret = block_init(&dev->block);
  if (ret < 0) {
    pr_err("ide: failed to inizialize block device '%s'", name);
    kfree(dev);
    return ret;
  }

  dev->block.name = name;
  dev->block.ops = &ide_block_device_ops;
  dev->block.kind = BLOCK_DEVICE_KIND_DISK;

  // TODO: fetch the sector size in IDENTIFY DEVICE
  dev->block.sector_size = 512;
  dev->block.sector_count = sector_count;

  pr_info("ide: %s detected (%u sectors)", name, sector_count);

  *out = dev;

  return KERR_OK;
}

static void ide_disk_release(struct object *obj) {
  struct device *dev = container_of(obj, struct device, obj);

  kfree(dev);
}

static const struct object_ops ide_disk_object_ops = {
    .release = ide_disk_release,
};

static int32_t ide_probe(struct device *dev) {
  if (!dev)
    return -KERR_INVAL;

  struct platform_device *pdev = container_of(dev, struct platform_device, dev);

  struct ide_priv *dev_priv = kzalloc(sizeof(*dev_priv));

  if (KERR_PTR_IS_ERR(dev_priv))
    return KERR_PTR_ERR(dev_priv);

  /*
   * Retrieve the controller's I/O port and IRQ resources
   */
  struct resource *primary_cmd = resource_get(
      pdev->resources, pdev->resource_count, RESOURCE_TYPE_PORT, 0);

  struct resource *primary_ctrl = resource_get(
      pdev->resources, pdev->resource_count, RESOURCE_TYPE_PORT, 1);

  struct resource *secondary_cmd = resource_get(
      pdev->resources, pdev->resource_count, RESOURCE_TYPE_PORT, 2);

  struct resource *secondary_ctrl = resource_get(
      pdev->resources, pdev->resource_count, RESOURCE_TYPE_PORT, 3);

  struct resource *primary_irq =
      resource_get(pdev->resources, pdev->resource_count, RESOURCE_TYPE_IRQ, 0);

  struct resource *secondary_irq =
      resource_get(pdev->resources, pdev->resource_count, RESOURCE_TYPE_IRQ, 1);

  if (KERR_PTR_IS_ERR(primary_cmd) || KERR_PTR_IS_ERR(primary_ctrl) ||
      KERR_PTR_IS_ERR(secondary_cmd) || KERR_PTR_IS_ERR(secondary_ctrl) ||
      KERR_PTR_IS_ERR(primary_irq) || KERR_PTR_IS_ERR(secondary_irq)) {
    pr_err("ide: missing controller resources");
    goto err_free_priv;
  }

  /*
   * Initialize the primary channel
   */
  struct ide_channel *primary = &dev_priv->controller.channels[0];

  primary->cmd_base = primary_cmd->port.start;
  primary->ctrl_base = primary_ctrl->port.start;
  primary->irq =
      irq_map_hwirq_to_irq(primary_irq->irq.map, primary_irq->irq.hwirq);

  /*
   * Initialize the secondary channel
   */
  struct ide_channel *secondary = &dev_priv->controller.channels[1];

  secondary->cmd_base = secondary_cmd->port.start;
  secondary->ctrl_base = secondary_ctrl->port.start;
  secondary->irq =
      irq_map_hwirq_to_irq(secondary_irq->irq.map, secondary_irq->irq.hwirq);

  /*
   * Verify that both channels have a valid IRQ mapping
   */
  if (primary->irq == IRQ_INVALID || secondary->irq == IRQ_INVALID) {
    pr_err("ide: failed to map controller IRQs");
    goto err_free_priv;
  }

  /*
   * Probe the primary master drive
   * TODO: probe other disk drives
   */
  struct ide_device *ide_dev = NULL;

  int32_t ret = ide_identify_device(primary, &ide_dev, IDE_DRIVE_MASTER,
                                    ide_device_names[0][0]);

  if (ret == KERR_OK) {
    primary->devices[IDE_DRIVE_MASTER] = ide_dev;

    // Create a device representing ata0 and register it
    struct device *disk = kzalloc(sizeof(*disk));

    if (KERR_PTR_IS_ERR(disk)) {
      ret = KERR_PTR_ERR(disk);
      goto err_free_ide_device;
    }

    ret = device_init(disk);
    if (ret < 0) {
      kfree(disk);
      goto err_free_ide_device;
    }

    disk->obj.name = ide_dev->block.name;
    disk->type = "ata";
    disk->obj.ops = &ide_disk_object_ops;

    ret = device_register(disk, &pdev->dev);
    if (ret < 0) {
      kfree(disk);
      goto err_free_ide_device;
    }

    ide_dev->block.dev = disk;

    /*
     * Register the device with the generic block subsystem
     */
    ret = block_register(&ide_dev->block);

    if (ret < 0) {
      pr_err("ide: failed to register ata0 (error=%d)", ret);

      primary->devices[IDE_DRIVE_MASTER] = NULL;
      device_unregister(disk);
      kfree(ide_dev);
    } else {
      /*
       * Detect and register disk partitions
       */
      ret = block_probe_partitions(&ide_dev->block);

      if (ret < 0) {
        pr_warn("ide: failed to probe partitions on ata0 (error=%d)", ret);
      } else {
        pr_info("ide: registered %d partitions on ata0", ret);
      }
    }
  } else if (ret == -KERR_NODEV) {
    pr_info("ide: no device found at ata0");
  } else {
    /*
     * The controller is usable even if this drive could not
     * be identified. Keep the controller bound
     */
    pr_err("ide: failed to identify ata0 (error=%d)", ret);
  }

  /*
   * The controller state is now owned by the platform device
   */
  pdev->dev.driver_data = dev_priv;

  return KERR_OK;

err_free_ide_device:
  primary->devices[IDE_DRIVE_MASTER] = NULL;
  kfree(ide_dev);
err_free_priv:
  kfree(dev_priv);
  return -KERR_INVAL;
}

static int32_t ide_remove(struct device *dev) {
  if (!dev)
    return -KERR_INVAL;

  struct platform_device *pdev = container_of(dev, struct platform_device, dev);

  struct ide_priv *dev_priv = dev->driver_data;

  if (!dev_priv)
    return -KERR_INVAL;

  // TODO: Unregister block devices and partitions
  // TODO: Release IDE devices
  // TODO: Free dev_priv

  dev->driver_data = NULL;

  return KERR_OK;
}

static struct platform_driver ide_driver = {
    .drv = {.obj = {.name = "ide"}, .probe = ide_probe, .remove = ide_remove},
};

int32_t __init ide_driver_init(void) {
  return platform_driver_register(&ide_driver);
}

INITCALL(INIT_DEVDRV, ide_driver_init);