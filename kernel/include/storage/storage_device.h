#ifndef STORAGE_STORAGE_DEVICE_H
#define STORAGE_STORAGE_DEVICE_H

#include <base/stddef.h>
#include <klib/list.h>

/**
 * @brief Generic interface for storage devices
 *
 * Storage drivers provide the implementation of the operations exposed
 * by this interface.
 */
struct storage_device {
  const char *name;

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
   * @brief Read sectors from the storage device
   *
   * Reads 'count' consecutive sectors starting at the specified LBA and copies
   * their contents into 'buffer'.
   *
   * @param dev Pointer to the storage device
   * @param lba LBA (Logical Block Address) of the first sector to read
   * @param count Number of consecutive sectors to read
   * @param buffer Destination buffer for the read data
   * @return KERR_OK on success, or a negative error code
   */
  int32_t (*read)(struct storage_device *dev, uint64_t lba, size_t count,
                  void *buffer);

  struct list_node storage_node;
};

#endif
