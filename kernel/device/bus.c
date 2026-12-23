#include <base/sections.h>
#include <base/stddef.h>
#include <device/bus.h>
#include <device/device.h>
#include <device/driver.h>
#include <kernel/error.h>
#include <kernel/object.h>
#include <log/printk.h>

static struct object buses_object;

struct object *bus_object(void) { return &buses_object; }

int32_t __init bus_system_init(void) {
  /* Object hierarchy init */
  KERR_TRY(object_init(&buses_object));

  buses_object.name = "buses";

  KERR_TRY(object_register(&buses_object, object_root()));

  return KERR_OK;
}

int32_t bus_init(struct bus *bus) {
  if (!bus)
    return -KERR_INVAL;

  KERR_TRY(object_init(&bus->obj));

  list_init(&bus->devices);
  list_init(&bus->drivers);

  return KERR_OK;
}

int32_t bus_register(struct bus *bus) {
  if (!bus || !bus->obj.name || !bus->match || !bus->probe)
    return -KERR_INVAL;

  KERR_TRY(object_register(&bus->obj, bus_object()));

  pr_debug("bus: registered '%s'\n", bus->obj.name);

  return KERR_OK;
}

int32_t bus_add_device(struct bus *bus, struct device *dev) {
  if (!bus || !dev)
    return -KERR_INVAL;

  pr_debug("device: registered '%s' on bus '%s'\n", dev->obj.name,
           bus->obj.name);

  list_insert_back(&bus->devices, &dev->bus_node);

  struct list_node *drv_node;
  list_for_each(drv_node, &bus->drivers) {
    struct driver *drv = container_of(drv_node, struct driver, bus_node);

    if (!bus->match(dev, drv))
      continue;

    pr_debug("device: probing driver '%s' for '%s'\n", drv->obj.name,
             dev->obj.name);

    int32_t ret = bus->probe(dev, drv);

    if (ret == KERR_OK) {
      dev->driver = drv;

      pr_debug("device: bound '%s' to driver '%s'\n", dev->obj.name,
               drv->obj.name);

      return KERR_OK;
    }

    pr_debug("device: probe by driver '%s' for '%s' failed: %d\n",
             drv->obj.name, dev->obj.name, ret);
  }

  return KERR_OK;
}

int32_t bus_add_driver(struct bus *bus, struct driver *drv) {
  if (!bus || !drv)
    return -KERR_INVAL;

  list_insert_back(&bus->drivers, &drv->bus_node);

  pr_debug("driver: registered '%s' on bus '%s'\n", drv->obj.name,
           bus->obj.name);

  struct list_node *dev_node;
  list_for_each(dev_node, &bus->devices) {
    struct device *dev = container_of(dev_node, struct device, bus_node);

    if (dev->driver)
      continue;

    if (!bus->match(dev, drv))
      continue;

    pr_debug("device: probing driver '%s' for '%s'\n", drv->obj.name,
             dev->obj.name);

    int32_t ret = bus->probe(dev, drv);

    if (ret == KERR_OK) {
      dev->driver = drv;

      pr_debug("device: bound '%s' to driver '%s'\n", dev->obj.name,
               drv->obj.name);

      break;
    }

    pr_debug("driver: probe by driver '%s' for '%s' failed: %d\n",
             drv->obj.name, dev->obj.name, ret);
  }

  return KERR_OK;
}