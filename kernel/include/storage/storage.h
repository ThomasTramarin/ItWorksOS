#ifndef STORAGE_STORAGE_H
#define STORAGE_STORAGE_H

#include <storage/storage_device.h>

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

#endif