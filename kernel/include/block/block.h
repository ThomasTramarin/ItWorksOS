#ifndef BLOCK_BLOCK_H
#define BLOCK_BLOCK_H

#include <block/block_device.h>
#include <block/partition.h>

/**
 * @brief Initialize a block device
 *
 * Initializes the list node, other parameters are left unchanged.
 *
 * @param block The block device to initialize
 * @return KERR_OK or a negative kernel error code
 */
int32_t block_init(struct block_device *block);

/**
 * @brief Register a block device
 *
 * Adds the block device to the block subsystem.
 * The device must remain allocated while registered.
 *
 * @param dev Pointer to the block device to register
 * @return KERR_OK on success, or a negative error code
 */
int32_t block_register(struct block_device *dev);

/**
 * @brief Unregister a block device
 *
 * Removes the block device from the block subsystem.
 *
 * @param dev Pointer to the block device to unregister
 * @return KERR_OK on success, or a negative error code
 */
int32_t block_unregister(struct block_device *dev);

/**
 * @brief Find a block device by name
 *
 * @param name Name of the block device to find
 * @return Pointer to the block device, or NULL if not found
 *
 * The returned pointer is borrowed and must not be freed.
 */
struct block_device *block_find(const char *name);

/**
 * @brief Read sectors from a block device
 *
 * Reads @p count consecutive sectors starting at @p lba.
 *
 * @param dev Pointer to the block device
 * @param lba LBA of the first sector to read
 * @param count Number of consecutive sectors to read
 * @param buffer Destination buffer for the read data
 * @return KERR_OK on success, or a negative error code
 */
int32_t block_read(struct block_device *dev, uint64_t lba, size_t count,
                   void *buffer);

/**
 * @brief Read sectors from a block device by name
 *
 * Finds the block device identified by @p name and invokes block_read().
 *
 * @param name Name of the block device
 * @param lba LBA of the first sector to read
 * @param count Number of consecutive sectors to read
 * @param buffer Destination buffer for the read data
 * @return KERR_OK on success, or a negative error code
 */
int32_t block_read_from_name(const char *name, uint64_t lba, size_t count,
                             void *buffer);

/**
 * @brief Get the number of registered block devices
 *
 * @return Number of registered block devices
 */
size_t block_count(void);

/**
 * @brief Detect and register partitions on a block device
 *
 * Reads the partition table from the specified block device and creates
 * the corresponding block device interfaces and generic device objects.
 *
 * @param dev Pointer to the block device to scan
 * @return Number of partitions detected and registered, or a negative
 *         kernel error code
 */
int32_t block_probe_partitions(struct block_device *dev);

/**
 * @brief Remove a block device from the block subsystem
 *
 * If the device represents a disk, all its registered partitions are
 * removed before removing the disk itself.
 *
 * If the device represents a partition, only that partition is removed.
 *
 * The block subsystem owns the memory allocated for partition objects
 * and is responsible for freeing it. The memory associated with a disk
 * remains owned by its driver, which is responsible for freeing it
 * after removal.
 *
 * @param dev Pointer to the block device to remove
 * @return KERR_OK on success, or a negative kernel error code
 */
int32_t block_remove(struct block_device *dev);

#endif