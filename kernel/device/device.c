#include <base/sections.h>
#include <device/bus.h>
#include <device/device.h>
#include <kernel/error.h>
#include <kernel/object.h>

static struct object devices_object;

struct object *device_object(void) { return &devices_object; };

int32_t __init device_system_init(void) {

  /* Object hierarcy init */
  KERR_TRY(object_init(&devices_object));
  KERR_TRY(object_register(&devices_object, object_root(), "devices"));

  return KERR_OK;
}

int32_t device_register(struct device *dev, struct device *parent) {
  if (!dev || !dev->bus || !dev->type || !dev->obj.name)
    return -KERR_INVAL;

  struct object *parent_obj = parent ? &parent->obj : device_object();

  KERR_TRY(object_register(&dev->obj, parent_obj, dev->obj.name));

  int32_t ret = bus_add_device(dev->bus, dev);

  if (ret < 0) {
    object_unregister(&dev->obj);
    return ret;
  }

  return KERR_OK;
}

int32_t device_init(struct device *dev) {
  if (!dev || !dev->obj.name || !dev->type)
    return -KERR_INVAL;

  const char *name = dev->obj.name;

  KERR_TRY(object_init(&dev->obj));

  dev->obj.name = name;
  dev->bus = NULL;
  dev->driver = NULL;
  dev->driver_data = NULL;

  list_node_init(&dev->bus_node);

  return KERR_OK;
}