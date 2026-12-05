#include <kernel/error.h>
#include <klib/memory.h>
#include <mm/kheap.h>
#include <storage/storage.h>
#include <storage/storage_device.h>

int32_t storage_partition_read(struct storage_device *dev, uint64_t lba,
                               size_t count, void *buffer) {
  if (!dev || !buffer || count == 0)
    return -KERR_INVAL;

  /*
   * The first element of a partition is the storage device
   */
  struct storage_partition *partition = (struct storage_partition *)dev;

  if (lba >= dev->sector_count || count > dev->sector_count - lba)
    return -KERR_RANGE;

  uint64_t parent_lba = partition->start_lba + lba;

  return storage_read(partition->parent, parent_lba, count, buffer);
}

int32_t storage_partition_create(struct storage_device *parent,
                                 const char *name, uint64_t start_lba,
                                 uint64_t sector_count,
                                 enum storage_partition_type type,
                                 struct storage_partition **out) {
  if (!parent || !name || !out || sector_count == 0 ||
      type == STORAGE_PARTITION_NONE)
    return -KERR_INVAL;

  if (start_lba >= parent->sector_count ||
      sector_count > parent->sector_count - start_lba)
    return -KERR_RANGE;

  struct storage_partition *partition =
      kmalloc(sizeof(struct storage_partition));

  if (KERR_PTR_IS_ERR(partition)) {
    return KERR_PTR_ERR(partition);
  }

  memset(partition, 0, sizeof(*partition));

  partition->parent = parent;
  partition->start_lba = start_lba;
  partition->type = type;
  partition->storage.name = name;
  partition->storage.sector_count = sector_count;
  partition->storage.read = storage_partition_read;
  partition->storage.sector_size = parent->sector_size;
  partition->storage.kind = STORAGE_DEVICE_KIND_PARTITION;

  int32_t ret = storage_register((struct storage_device *)partition);

  if (ret < 0) {
    kfree(partition);
    return ret;
  }

  *out = partition;

  return KERR_OK;
}

int32_t storage_partition_destroy(struct storage_partition *partition) {
  if (!partition)
    return -KERR_INVAL;

  int32_t ret = storage_unregister(&partition->storage);

  if (ret < 0)
    return ret;

  kfree((void *)partition->storage.name);
  kfree(partition);

  return KERR_OK;
}