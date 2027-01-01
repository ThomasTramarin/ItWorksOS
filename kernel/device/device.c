#include <base/sections.h>
#include <device/bus.h>
#include <device/device.h>
#include <kernel/error.h>
#include <kernel/object.h>

static const struct object_ops devices_object_ops = {.release = NULL};

static struct object devices_object;

struct object *device_object(void) { return &devices_object; };

int32_t __init device_system_init(void) {

  /* Object hierarcy init */
  KERR_TRY(object_init(&devices_object));
  devices_object.name = "devices";
  devices_object.flags |= OBJECT_FLAG_PERMANENT;
  devices_object.ops = &devices_object_ops;
  KERR_TRY(object_register(&devices_object, object_root()));

  return KERR_OK;
}

int32_t device_init(struct device *dev) {
  if (!dev)
    return -KERR_INVAL;

  KERR_TRY(object_init(&dev->obj));

  dev->bus = NULL;
  dev->driver = NULL;
  dev->driver_data = NULL;

  list_node_init(&dev->bus_node);

  return KERR_OK;
}

int32_t device_register(struct device *dev, struct device *parent) {
  struct object *parent_obj;
  int32_t ret;

  if (!dev || !dev->type || !dev->obj.name)
    return -KERR_INVAL;

  parent_obj = parent ? &parent->obj : device_object();

  KERR_TRY(object_register(&dev->obj, parent_obj));

  if (!dev->bus)
    return KERR_OK;

  ret = object_get(&dev->bus->obj);
  if (ret < 0)
    goto failed;

  ret = bus_add_device(dev->bus, dev);
  if (ret < 0) {
    object_put(&dev->bus->obj);
    goto failed;
  }

  return KERR_OK;

failed:
  object_unregister(&dev->obj);
  return ret;
}

int32_t device_unregister(struct device *dev) {
  if (!dev)
    return -KERR_INVAL;

  /*
   * Remove the device from its bus
   */
  if (dev->bus) {
    struct bus *bus = dev->bus;

    KERR_TRY(bus_remove_device(bus, dev));

    KERR_TRY(object_put(&bus->obj));
  }

  /*
   * Unregister the embedded object
   */
  return object_unregister(&dev->obj);
}