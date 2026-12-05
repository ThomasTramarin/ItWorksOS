#include "storage/storage_partition.h"
#include <base/stddef.h>
#include <kernel/error.h>
#include <klib/list.h>
#include <klib/string.h>
#include <mm/kheap.h>
#include <storage/mbr.h>
#include <storage/storage.h>
#include <storage/storage_device.h>

/**
 * @brief List of all registered storage devices
 *
 * Contains both disks and partitions
 */
static struct list storage_devices = LIST_INIT(storage_devices);

int32_t storage_register(struct storage_device *dev) {
  if (!dev || !dev->name)
    return -KERR_INVAL;

  if (storage_get(dev->name))
    return -KERR_EXISTS;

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

int32_t storage_probe_partitions(struct storage_device *dev) {
  if (!dev)
    return -KERR_INVAL;

  uint8_t *buf = kmalloc(dev->sector_size);

  if (KERR_PTR_IS_ERR(buf))
    return KERR_PTR_ERR(buf);

  int32_t ret = storage_read(dev, 0, 1, buf);

  if (ret < 0) {
    kfree(buf);
    return ret;
  }

  ret = mbr_scan(dev, buf, dev->sector_size);

  kfree(buf);

  return ret;
}

int32_t storage_remove(struct storage_device *dev) {
  if (!dev)
    return -KERR_INVAL;

  if (dev->kind == STORAGE_DEVICE_KIND_DISK) {

    struct list_node *node;
    struct list_node *next;

    list_for_each_safe(node, next, &storage_devices) {
      struct storage_device *current =
          container_of(node, struct storage_device, storage_node);

      if (current->kind != STORAGE_DEVICE_KIND_PARTITION)
        continue;

      struct storage_partition *partition = (struct storage_partition *)current;

      /*
       * Deallocate and unregister partitions
       */
      if (partition->parent == dev) {
        int32_t ret = storage_partition_destroy(partition);

        if (ret < 0)
          return ret;
      }
    }

    /*
     * Unregister the disk itself
     * The driver owns the storage_device of the disk, which is responsible for
     * freeing it
     */
    return storage_unregister(dev);
  } else if (dev->kind == STORAGE_DEVICE_KIND_PARTITION) {
    return storage_partition_destroy((struct storage_partition *)dev);
  } else {
    return -KERR_INVAL;
  }
}