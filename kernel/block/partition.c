#include <base/stddef.h>
#include <block/block.h>
#include <block/block_device.h>
#include <block/partition.h>
#include <device/device.h>
#include <kernel/error.h>
#include <kernel/object.h>
#include <klib/memory.h>
#include <mm/kheap.h>

static void block_partition_device_release(struct object *obj) {
  if (!obj)
    return;

  struct device *dev = container_of(obj, struct device, obj);

  kfree((void *)dev->obj.name);
  kfree(dev);
}

static const struct object_ops block_partition_device_ops = {
    .release = block_partition_device_release,
};

int32_t block_partition_device_create(struct block_device *parent, char *name,
                                      struct device **out) {
  if (!parent || !parent->dev || !name || !out)
    return -KERR_INVAL;

  struct device *dev = kzalloc(sizeof(*dev));

  if (KERR_PTR_IS_ERR(dev))
    return KERR_PTR_ERR(dev);

  int32_t ret = device_init(dev);

  if (ret < 0) {
    kfree(dev);
    return ret;
  }

  dev->type = "block";
  dev->obj.name = name;
  dev->obj.ops = &block_partition_device_ops;

  ret = device_register(dev, parent->dev);

  if (ret < 0) {
    /*
     * device_register() did not register the device.
     * The caller still owns name.
     */
    kfree(dev);
    return ret;
  }

  /*
   * The device now owns name and its own allocation.
   */
  *out = dev;

  return KERR_OK;
}

static int32_t block_partition_read(struct block_device *dev, uint64_t lba,
                                    size_t count, void *buffer) {
  if (!dev || !buffer || count == 0)
    return -KERR_INVAL;

  /*
   * The first element of a partition is the block device
   */
  struct block_partition *partition = (struct block_partition *)dev;

  if (lba >= dev->sector_count || count > dev->sector_count - lba)
    return -KERR_RANGE;

  uint64_t parent_lba = partition->start_lba + lba;

  return block_read(partition->parent, parent_lba, count, buffer);
}

static const struct block_device_ops block_partition_ops = {
    .read = block_partition_read,
};

int32_t block_partition_create(struct device *dev, struct block_device *parent,
                               const char *name, uint64_t start_lba,
                               uint64_t sector_count,
                               enum block_partition_type type,
                               struct block_partition **out) {
  if (!dev || !parent || !name || !out || sector_count == 0 ||
      type == BLOCK_PARTITION_NONE)
    return -KERR_INVAL;

  if (parent->kind != BLOCK_DEVICE_KIND_DISK)
    return -KERR_INVAL;

  if (start_lba >= parent->sector_count ||
      sector_count > parent->sector_count - start_lba)
    return -KERR_RANGE;

  struct block_partition *partition = kmalloc(sizeof(struct block_partition));

  if (KERR_PTR_IS_ERR(partition))
    return KERR_PTR_ERR(partition);

  memset(partition, 0, sizeof(*partition));

  partition->parent = parent;
  partition->start_lba = start_lba;
  partition->type = type;

  partition->block.name = name;
  partition->block.dev = dev;
  partition->block.sector_size = parent->sector_size;
  partition->block.sector_count = sector_count;
  partition->block.kind = BLOCK_DEVICE_KIND_PARTITION;
  partition->block.ops = &block_partition_ops;

  int32_t ret = block_init(&partition->block);

  if (ret < 0)
    goto error;

  ret = object_get(&parent->dev->obj);

  if (ret < 0)
    goto error;

  ret = block_register(&partition->block);

  if (ret < 0) {
    object_put(&parent->dev->obj);
    goto error;
  }

  *out = partition;

  return KERR_OK;

error:
  kfree(partition);
  return ret;
}

int32_t block_partition_destroy(struct block_partition *partition) {
  if (!partition)
    return -KERR_INVAL;

  struct device *dev = partition->block.dev;

  int32_t ret = block_unregister(&partition->block);

  if (ret < 0)
    return ret;

  ret = device_unregister(dev);

  if (ret < 0)
    return ret;

  KERR_TRY(object_put(&partition->parent->dev->obj));

  kfree(partition);

  return KERR_OK;
}