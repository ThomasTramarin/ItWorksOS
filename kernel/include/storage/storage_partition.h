#ifndef STORAGE_STORAGE_PARTITION_H
#define STORAGE_STORAGE_PARTITION_H

#include <storage/storage_device.h>

enum storage_partition_type {
  STORAGE_PARTITION_NONE = 0,
  STORAGE_PARTITION_MBR,
};

/**
 * @brief Partition interface
 *
 * A partition uses the same interface of a storage device
 * and so is stored as a storage_device with the name:
 * <disk_name>p<partition_number> (e.g. ata0p1 is the first partition of the
 * ata0 device)
 *
 * The partition has also a start_lba field, because storage_device
 * only stores the total_sectors value.
 *
 */
struct storage_partition {
  /*
   * The first member of a partition is (and must be) the storage_device,
   * so it is possible to call storage_read and pass to it a
   * struct storage_partition*.
   */
  struct storage_device storage;

  /* The storage device where the partition resides */
  struct storage_device *parent;

  uint64_t start_lba;

  enum storage_partition_type type;

  union {
    struct {
      bool bootable;
      uint8_t type;
    } mbr;
  };
};

/**
 * @brief Create a new partition of a disk
 *
 * @param parent pointer to the parent storage_device (the disk)
 * @param name dynamically allocated partition name
 * @param start_lba the first sector of the partition
 * @param sector_count the number of sectors of the partition
 * @param type enum storage_partition_type
 * @param out Pointer to the allocated structure
 * @return KERR_OK on success, or a negative kernel error code
 *
 * On success, ownership of name is transferred to the partition.
 *
 * The returned partition is owned by the caller and must be released
 * with storage_partition_destroy().
 */
int32_t storage_partition_create(struct storage_device *parent,
                                 const char *name, uint64_t start_lba,
                                 uint64_t sector_count,
                                 enum storage_partition_type type,
                                 struct storage_partition **out);

/**
 * @brief Unregister and destroy a partition
 *
 * Frees the partition name and the partition structure.
 *
 * @param partition pointer to the partition to remove
 * @return KERR_OK on success, or a negative kernel error code
 */
int32_t storage_partition_destroy(struct storage_partition *partition);

#endif