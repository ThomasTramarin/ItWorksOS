#include <device/bus.h>
#include <device/driver.h>
#include <kernel/error.h>
#include <kernel/object.h>
#include <log/printk.h>

static const struct object_ops drivers_object_ops = {.release = NULL};

static struct object drivers_object;

struct object *driver_object(void) { return &drivers_object; }

int32_t driver_system_init(void) {

  /* Object hierarcy init */
  KERR_TRY(object_init(&drivers_object));
  drivers_object.name = "drivers";
  drivers_object.flags |= OBJECT_FLAG_PERMANENT;
  drivers_object.ops = &drivers_object_ops;
  KERR_TRY(object_register(&drivers_object, object_root()));

  return KERR_OK;
}

int32_t driver_init(struct driver *drv) {
  if (!drv)
    return -KERR_INVAL;

  KERR_TRY(object_init(&drv->obj));

  list_node_init(&drv->bus_node);

  return KERR_OK;
}

/**
 * @brief Register a driver in the kernel device model
 *
 * Registers the driver as a child of the driver root object and
 * associates it with the specified bus.
 * The bus attempts to match the driver with compatible devices
 * and probe them.
 *
 * @pre @p drv->obj.name must be set.
 * @pre @p drv->bus must be valid.
 * @pre @p drv->probe must be set.
 *
 * @param drv Driver to register
 * @return KERR_OK on success or a negative kernel error code
 */

int32_t driver_register(struct driver *drv) {
  if (!drv || !drv->obj.name || !drv->bus || !drv->probe)
    return -KERR_INVAL;

  KERR_TRY(object_register(&drv->obj, driver_object()));

  int32_t ret = bus_add_driver(drv->bus, drv);

  if (ret < 0) {
    object_unregister(&drv->obj);
    return ret;
  }

  pr_debug("driver: registered '%s'\n", drv->obj.name);

  return KERR_OK;
}
