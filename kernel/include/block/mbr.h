#ifndef BLOCK_MBR_H
#define BLOCK_MBR_H

#include <block/block_device.h>

/**
 * @brief Parses the MBR and creates partitions
 *
 * @return the number of partitions created or a negative kernel error code
 */
int32_t mbr_scan(struct block_device *parent, uint8_t *buf, size_t size);

#endif