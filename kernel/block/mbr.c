#include <base/compiler.h>
#include <block/block.h>
#include <block/block_device.h>
#include <block/partition.h>
#include <device/device.h>
#include <kernel/error.h>
#include <klib/endian.h>
#include <klib/printf.h>
#include <klib/string.h>
#include <log/printk.h>
#include <mm/kheap.h>

/**
 * @brief MBR partition handling
 *
 * The current implementation does not support EBR (Extended Boot Record)
 * but only four primary partitions.
 *
 * Only LBA is considered, CHS addressing is not used
 */

#define MBR_PARTITION_BOOTABLE 0x80

#define MBR_PARTITION_TYPE_UNUSED 0x00
#define MBR_PARTITION_TYPE_FAT32_LBA 0x0C
#define MBR_PARTITION_TYPE_EXTENDED_CHS 0x05
#define MBR_PARTITION_TYPE_EXTENDED_LBA 0x0F

struct mbr_partition_record {
  uint8_t boot_flag;
  uint8_t start_chs[3];
  uint8_t type;
  uint8_t end_chs[3];
  uint8_t start_lba[4];
  uint8_t sectors_count[4];
} __packed;

struct mbr {
  uint8_t boot_code[440];
  uint8_t unique_disk_signature[4];
  uint8_t unknown[2];
  struct mbr_partition_record partition_table[4];
  uint8_t signature[2];
} __packed;

static bool mbr_partition_valid(struct block_device *parent, uint32_t start_lba,
                                uint32_t sectors_count) {
  if (sectors_count == 0)
    return false;

  if (start_lba >= parent->sector_count)
    return false;

  if (sectors_count > parent->sector_count - start_lba)
    return false;

  return true;
}

int32_t mbr_scan(struct block_device *parent, uint8_t *buf, size_t size) {
  if (!parent || !buf || size < 512)
    return -KERR_INVAL;

  struct mbr *mbr = (struct mbr *)buf;

  /*
   * Check the MBR signature
   */
  if (mbr->signature[0] != 0x55 || mbr->signature[1] != 0xAA) {
    return -KERR_INVAL;
  }

  int32_t created = 0;

  pr_debug("mbr: scanning disk '%s'\n", parent->name);

  /*
   * Iterate over each partition
   * The first partition starts at offset 0x1BE
   * Each partition is represented by a 16-bytes structure
   */
  for (int i = 0; i < 4; i++) {
    struct mbr_partition_record *part = &mbr->partition_table[i];

    /*
     * Convert those fields from little endian to host endian
     */
    uint32_t start_lba = read_le32(part->start_lba);
    uint32_t sectors_count = read_le32(part->sectors_count);

    if (part->type == MBR_PARTITION_TYPE_UNUSED)
      continue;

    /*
     * Extended partitions not supported yet
     */
    if (part->type == MBR_PARTITION_TYPE_EXTENDED_CHS ||
        part->type == MBR_PARTITION_TYPE_EXTENDED_LBA)
      continue;

    if (!mbr_partition_valid(parent, start_lba, sectors_count))
      continue;

    /*
     * Generate the partition name
     * MBR partition numbers range from 1 to 4
     */
    int name_len = snprintf(NULL, 0, "%sp%d", parent->name, i + 1);

    if (name_len < 0)
      continue;

    char *part_name = kmalloc((size_t)name_len + 1);
    if (KERR_PTR_IS_ERR(part_name))
      continue;

    snprintf(part_name, (size_t)name_len + 1, "%sp%d", parent->name, i + 1);

    /*
     * Create the generic device representing this partition
     */
    struct device *partition_dev;

    int32_t ret =
        block_partition_device_create(parent, part_name, &partition_dev);

    if (ret < 0) {
      pr_warn("mbr: failed to create partition device '%s' (error=%d)\n",
              part_name, ret);

      kfree(part_name);
      continue;
    }

    /*
     * Create and register the block device interface
     */
    struct block_partition *new;

    ret = block_partition_create(partition_dev, parent, part_name, start_lba,
                                 sectors_count, BLOCK_PARTITION_MBR, &new);

    if (ret < 0) {
      pr_warn("mbr: failed to create partition '%s' (error=%d)\n", part_name,
              ret);

      /*
       * The device owns part_name.
       * Its release callback will free it.
       */
      device_unregister(partition_dev);
      continue;
    }

    new->mbr.bootable = part->boot_flag == MBR_PARTITION_BOOTABLE;
    new->mbr.type = part->type;

    pr_info("mbr: registered partition '%s' (start=%u, sectors=%u)\n",
            new->block.name, start_lba, sectors_count);

    created++;
  }

  return created;
}
