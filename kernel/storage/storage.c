#include <base/stddef.h>
#include <kernel/error.h>
#include <klib/list.h>
#include <klib/string.h>
#include <storage/storage.h>
#include <storage/storage_device.h>

/**
 * @brief List of all registered storage devices
 *
 * Contains both disks and partitions
 */
static struct list storage_devices = LIST_INIT(storage_devices);

int32_t storage_register(struct storage_device *dev) {
  if (!dev)
    return -KERR_INVAL;

  list_insert_back(&storage_devices, &dev->storage_node);

  return KERR_OK;
}

int32_t storage_unregister(struct storage_device *dev) {
  if (!dev)
    return -KERR_INVAL;

  list_remove(&dev->storage_node);

  return KERR_OK;
}

struct storage_device *storage_get(const char *name) {
  if (!name)
    return NULL;

  struct list_node *node;
  list_for_each(node, &storage_devices) {
    struct storage_device *dev =
        container_of(node, struct storage_device, storage_node);

    if (dev->name && strcmp(dev->name, name) == 0) {
      return dev;
    }
  }

  return NULL;
}

int32_t storage_read(struct storage_device *dev, uint64_t lba, uint32_t count,
                     void *buffer) {
  if (!dev || !buffer || count == 0 || !dev->read)
    return -KERR_INVAL;

  /*
   * Validate the LBA range
   */
  if (lba >= dev->sector_count || count > dev->sector_count - lba)
    return -KERR_RANGE;

  return dev->read(dev, lba, count, buffer);
}

int32_t storage_read_from_name(const char *name, uint64_t lba, uint32_t count,
                               void *buffer) {

  struct storage_device *dev = storage_get(name);

  if (!dev)
    return -KERR_NODEV;

  return storage_read(dev, lba, count, buffer);
}

size_t storage_count(void) {
  size_t count = 0;

  struct list_node *node;
  list_for_each(node, &storage_devices) { count++; }

  return count;
}