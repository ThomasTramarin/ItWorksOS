#ifndef BLOCK_PARTITION_H
#define BLOCK_PARTITION_H

#include <block/block_device.h>

enum block_partition_type {
  BLOCK_PARTITION_NONE = 0,
  BLOCK_PARTITION_MBR,
};

struct device;

/**
 * @brief Partition interface
 *
 * Represents a logical partition of a parent block device.
 *
 * A partition exposes the same block interface as its parent device and
 * can therefore be used with generic block operations.
 *
 * The partition device is named using the format:
 * <disk_name>p<partition_number> (e.g. ata0p1).
 *
 */
struct block_partition {
  /**
   * @brief Block device interface
   *
   * Must be the first member of this structure, allowing a block_device
   * pointer to be converted into a block_partition pointer.
   */
  struct block_device block;

  /**
   * @brief Parent block device
   *
   * The block device containing this partition.
   */
  struct block_device *parent;

  /**
   * @brief First sector of the partition on the parent device
   */
  uint64_t start_lba;

  /**
   * @brief Partition table format
   */
  enum block_partition_type type;

  /**
   * @brief Partition table-specific information
   */
  union {
    struct {
      bool bootable;
      uint8_t type;
    } mbr;
  };
};

int32_t block_partition_device_create(struct block_device *parent, char *name,
                                      struct device **out);

/**
 * @brief Create a new partition of a block device
 *
 * Allocates and initializes a partition and its associated block device
 * interface.
 *
 * @param dev Pointer to the partition device
 * @param parent Pointer to the parent block device
 * @param name Dynamically allocated partition name
 * @param start_lba First sector of the partition on the parent device
 * @param sector_count Number of sectors in the partition
 * @param type Partition table format
 * @param out Pointer to the resulting partition
 * @return KERR_OK on success, or a negative error code
 *
 * On success, ownership of @p name is transferred to the partition.
 * The returned partition is owned by the caller and must be released
 * with block_partition_destroy().
 */
int32_t block_partition_create(struct device *dev, struct block_device *parent,
                               const char *name, uint64_t start_lba,
                               uint64_t sector_count,
                               enum block_partition_type type,
                               struct block_partition **out);

/**
 * @brief Destroy a block partition
 *
 * Unregisters the partition from the block subsystem and releases
 * its allocated resources.
 *
 * @param partition Pointer to the partition to destroy
 * @return KERR_OK on success, or a negative error code
 */
int32_t block_partition_destroy(struct block_partition *partition);

#endif