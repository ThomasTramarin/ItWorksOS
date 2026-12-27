#ifndef DEVICE_DRIVER_H
#define DEVICE_DRIVER_H

#include <kernel/object.h>
#include <klib/list.h>

struct bus;
struct device;

struct driver {
  struct object obj;

  /**
   * @brief Bus to which the driver belongs
   *
   * A driver must belong to a bus, which handles device matching
   * and binding through its match and probe operations.
   */
  struct bus *bus;

  /**
   * @brief Intrusive node used to link the driver into the bus driver list
   */
  struct list_node bus_node;

  /**
   * @brief Probe callback (mandatory)
   *
   * Initializes the device and binds it to this driver.
   */
  int32_t (*probe)(struct device *dev);

  /**
   * @brief Remove callback (optional)
   *
   * Releases the resources allocated during probing.
   */
  int32_t (*remove)(struct device *dev);
};

/**
 * @brief Get the root object of the driver subsystem
 *
 * @return Pointer to the driver root object
 */
struct object *driver_object(void);

/**
 * @brief Initialize the driver subsystem
 *
 * Initializes and registers the driver root object in the kernel
 * object hierarchy.
 *
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t driver_system_init(void);

/**
 * @brief Initialize a driver
 *
 * Initializes the embedded kernel object and the driver-specific
 * runtime fields. The bus node is initialized.
 *
 * Configuration fields, such as the object name, bus and probe
 * callback, remain unchanged.
 *
 * The driver is left unregistered.
 *
 * @param drv Driver to initialize
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t driver_init(struct driver *drv);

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
 *
 * @param drv Driver to register
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t driver_register(struct driver *drv);

#endif