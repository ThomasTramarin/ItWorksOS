#ifndef STORAGE_MBR_H
#define STORAGE_MBR_H

#include <storage/storage_device.h>

/**
 * @brief Parses the MBR and creates partitions
 *
 * @return the number of partitions created or a negative kernel error code
 */
int32_t mbr_scan(struct storage_device *parent, uint8_t *buf, size_t size);

#endif