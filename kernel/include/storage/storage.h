#ifndef STORAGE_STORAGE_H
#define STORAGE_STORAGE_H

#include <storage/storage_device.h>
#include <storage/storage_partition.h>

/**
 * @brief Register a storage device
 *
 * The device must remain allocated while registered
 *
 * @return KERR_OK on success, or negative error code
 */
int32_t storage_register(struct storage_device *dev);

/**
 * @brief Unregister a storage device
 * @return KERR_OK on success, or negative error code
 */
int32_t storage_unregister(struct storage_device *dev);

/**
 * @brief Find a storage device by name
 *
 * @return pointer to a storage device or NULL if not found
 *
 * The returned pointer is owned by the driver who created
 * the device and must not be freed
 */
struct storage_device *storage_get(const char *name);

/**
 * @brief Read sectors from a storage device
 *
 * @return KERR_OK on success, or negative error code
 */
int32_t storage_read(struct storage_device *dev, uint64_t lba, uint32_t count,
                     void *buffer);

/**
 * @brief Read sectors from a storage device by using its name
 *
 * This function is a shortcut that gets the storage_device and calls
 * storage_read
 *
 * @return KERR_OK on success, or negative error code
 */
int32_t storage_read_from_name(const char *name, uint64_t lba, uint32_t count,
                               void *buffer);

/**
 * @brief Return the number of registered storage devices
 * @return Number of registered devices, the function never fails
 */
size_t storage_count(void);

/**
 * @brief Detects and registers partitions on a storage device
 *
 * Reads the partition table from the device and creates the corresponding
 * storage_partition objects
 *
 * @param dev pointer to the storage device to scan
 * @return the number of partitions detected and registered, or a negative
 *         kernel error code
 */
int32_t storage_probe_partitions(struct storage_device *dev);

/**
 * @brief Removes a storage device from the storage subsystem
 *
 * If the device is a disk, all its registered partitions are destroyed and
 * unregistered before unregistering the disk itself.
 *
 * If the device is a partition, only that partition is destroyed and
 * unregistered.
 *
 * The storage subsystem owns the memory allocated for partitions and is
 * responsible for freeing it. The memory associated with a physical disk
 * remains owned by its driver, which is responsible for freeing it after
 * removal.
 *
 * @param dev The storage device to remove
 *
 * @return KERR_OK on success, or a negative kernel error code
 */
int32_t storage_remove(struct storage_device *dev);

#endif