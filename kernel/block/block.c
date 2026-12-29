#include <base/stddef.h>
#include <block/block.h>
#include <block/block_device.h>
#include <block/mbr.h>
#include <block/partition.h>
#include <device/device.h>
#include <kernel/error.h>
#include <kernel/object.h>
#include <klib/list.h>
#include <klib/string.h>
#include <mm/kheap.h>

/**
 * @brief List of all registered block devices
 *
 * Contains both disks and partitions
 */
static struct list block_devices = LIST_INIT(block_devices);

int32_t block_init(struct block_device *dev) {
  if (!dev)
    return -KERR_INVAL;

  list_node_init(&dev->node);

  return KERR_OK;
}

static bool block_device_is_valid(const struct block_device *dev) {
  if (!dev || !dev->name || !dev->dev || !dev->ops || !dev->ops->read)
    return false;

  if (dev->sector_size == 0 || dev->sector_count == 0)
    return false;

  if (dev->kind != BLOCK_DEVICE_KIND_DISK &&
      dev->kind != BLOCK_DEVICE_KIND_PARTITION)
    return false;

  return true;
}

int32_t block_register(struct block_device *dev) {
  if (!block_device_is_valid(dev))
    return -KERR_INVAL;

  if (block_find(dev->name))
    return -KERR_EXISTS;

  KERR_TRY(object_get(&dev->dev->obj));

  list_insert_back(&block_devices, &dev->node);

  return KERR_OK;
}

int32_t block_unregister(struct block_device *dev) {
  if (!dev)
    return -KERR_INVAL;

  if (!dev->name || block_find(dev->name) != dev)
    return -KERR_NODEV;

  KERR_TRY(object_put(&dev->dev->obj));

  list_remove(&dev->node);

  return KERR_OK;
}

struct block_device *block_find(const char *name) {
  if (!name)
    return NULL;

  struct list_node *node;
  list_for_each(node, &block_devices) {
    struct block_device *dev = container_of(node, struct block_device, node);

    if (dev->name && strcmp(dev->name, name) == 0) {
      return dev;
    }
  }

  return NULL;
}

size_t block_count(void) {
  size_t count = 0;

  struct list_node *node;
  list_for_each(node, &block_devices) { count++; }

  return count;
}

int32_t block_probe_partitions(struct block_device *dev) {
  if (!block_device_is_valid(dev) || dev->kind != BLOCK_DEVICE_KIND_DISK)
    return -KERR_INVAL;

  uint8_t *buf = kzalloc(dev->sector_size);

  if (KERR_PTR_IS_ERR(buf))
    return KERR_PTR_ERR(buf);

  int32_t ret = block_read(dev, 0, 1, buf);

  if (ret < 0) {
    kfree(buf);
    return ret;
  }

  ret = mbr_scan(dev, buf, dev->sector_size);

  kfree(buf);

  return ret;
}

int32_t block_remove(struct block_device *dev) {
  if (!block_device_is_valid(dev))
    return -KERR_INVAL;

  if (dev->kind == BLOCK_DEVICE_KIND_DISK) {

    struct list_node *node;
    struct list_node *next;

    list_for_each_safe(node, next, &block_devices) {
      struct block_device *current =
          container_of(node, struct block_device, node);

      if (current->kind != BLOCK_DEVICE_KIND_PARTITION)
        continue;

      struct block_partition *partition = (struct block_partition *)current;

      /*
       * Deallocate and unregister partitions
       */
      if (partition->parent != dev)
        continue;

      KERR_TRY(block_partition_destroy(partition));
    }

    /*
     * Unregister the disk itself
     * The driver owns the block_device of the disk, which is responsible for
     * freeing it
     */
    return block_unregister(dev);
  } else if (dev->kind == BLOCK_DEVICE_KIND_PARTITION) {
    return block_partition_destroy((struct block_partition *)dev);
  } else {
    return -KERR_INVAL;
  }
}

int32_t block_read(struct block_device *dev, uint64_t lba, size_t count,
                   void *buffer) {
  if (!block_device_is_valid(dev) || !buffer || count == 0)
    return -KERR_INVAL;

  if (lba >= dev->sector_count || count > dev->sector_count - lba)
    return -KERR_RANGE;

  return dev->ops->read(dev, lba, count, buffer);
}

int32_t block_read_from_name(const char *name, uint64_t lba, uint32_t count,
                             void *buffer) {

  struct block_device *dev = block_find(name);

  if (!dev)
    return -KERR_NODEV;

  return block_read(dev, lba, count, buffer);
}