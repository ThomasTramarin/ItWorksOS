#ifndef BLOCK_BLOCK_DEVICE_H
#define BLOCK_BLOCK_DEVICE_H

#include <base/stddef.h>
#include <klib/list.h>

struct device;
struct block_device_ops;

/**
 * @brief Block device kind
 *
 * Identifies the type of block device represented by the interface.
 */
enum block_device_kind {
  BLOCK_DEVICE_KIND_DISK = 0,
  BLOCK_DEVICE_KIND_PARTITION
};

/**
 * @brief Generic interface for block devices
 *
 * Represents a device that provides access to data through
 * fixed-size, addressable sectors.
 *
 * Block drivers and partition implementations provide the
 * operations exposed by this interface.
 */
struct block_device {
  /**
   * @brief Block device name identifier
   */
  const char *name;

  /**
   * @brief Device providing this block interface
   *
   * Pointer to the device associated with this block device.
   * Must not be NULL and the device must be registered in the kernel
   * device model.
   *
   * On block device registration, the subsystem takes a reference to
   * the device with object_get() and releases it on unregistration with
   * object_put().
   */
  struct device *dev;

  /* PROPERTIES */

  /**
   * @brief Size of a logical sector in bytes
   *
   * This value specifies the number of bytes contained in a single
   * logical sector exposed by the device.
   */
  uint32_t sector_size;

  /**
   * @brief Total number of addressable sectors
   *
   * Valid sector addresses range from 0 to sector_count - 1.
   */
  uint64_t sector_count;

  /**
   * @brief Kind of block device
   *
   * Identifies whether the block device represents a whole disk or
   * a partition.
   */
  enum block_device_kind kind;

  /* OPERATIONS */
  const struct block_device_ops *ops;

  struct list_node node;
};

/**
 * @brief Block device operations
 *
 * Defines the operations supported by a block device.
 */
struct block_device_ops {
  /**
   * @brief Read sectors from the block device
   *
   * Reads @p count consecutive sectors starting at the specified LBA
   * and copies their contents into @p buffer.
   *
   * @param dev Pointer to this block device instance
   * @param lba LBA (Logical Block Address) of the first sector to read
   * @param count Number of consecutive sectors to read
   * @param buffer Destination buffer for the read data
   * @return KERR_OK on success, or a negative error code
   */
  int32_t (*read)(struct block_device *dev, uint64_t lba, size_t count,
                  void *buffer);
};

#endif
