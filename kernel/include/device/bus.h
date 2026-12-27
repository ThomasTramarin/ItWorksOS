#ifndef DEVICE_BUS_H
#define DEVICE_BUS_H

#include <base/stdbool.h>
#include <kernel/object.h>
#include <klib/list.h>

/**
 * @file bus.h
 * @brief Device bus management
 *
 * Provides the generic bus abstraction used to associate devices with
 * drivers and manage their matching and probing.
 *
 * All registered buses are attached as children of the global bus root
 * object, accessible through bus_object().
 */

struct device;
struct driver;

/**
 * @brief Generic bus structure
 *
 * A bus maintains the devices and drivers associated with it.
 * It is responsible for matching compatible drivers with devices
 * and initiating the device probing process.
 */
struct bus {
  struct object obj;

  struct list drivers;
  struct list devices;

  /**
   * @brief Match a device with a compatible driver
   *
   * Determines whether a driver is compatible with a device according
   * to the bus-specific matching rules.
   *
   * This function is called when either a device or a driver is added
   * to the bus.
   *
   * @param dev Device to match
   * @param drv Driver to match
   * @return true if the driver matches the device, false otherwise
   */
  bool (*match)(struct device *dev, struct driver *drv);

  /**
   * @brief Probe a device with a driver
   *
   * Initiates the probing process after a successful match.
   * The bus may perform bus-specific preparation before invoking
   * the driver's probe callback.
   *
   * @param dev Device to probe
   * @param drv Driver to use for probing
   * @return KERR_OK on success or a negative kernel error code
   */
  int32_t (*probe)(struct device *dev, struct driver *drv);
};

/**
 * @brief Initialize a bus
 *
 * Initializes the embedded kernel object and the device and driver lists.
 * The object's name and operations remain unchanged.
 *
 * @param bus Bus to initialize
 * @return KERR_OK on success or -KERR_INVAL if @p bus is NULL, or a
 *         negative error code from object_init().
 */
int32_t bus_init(struct bus *bus);

/**
 * @brief Register a bus
 *
 * Registers the bus as a child of the global bus root object
 * in the object hierarchy.
 *
 * @pre @p bus has been initialized with bus_init().
 * @pre @p bus.obj->name must be set.
 * @pre @p bus is not already registered.
 *
 * @param bus Bus to register
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t bus_register(struct bus *bus);

/**
 * @brief Add a device to a bus
 *
 * Associates a device with the specified bus and attempts to find
 * a compatible driver. If a matching driver is found, initiates
 * the device probing process.
 *
 * @pre @p bus is registered.
 * @pre @p dev is registered in the device model.
 * @pre @p dev is not already associated with a bus.
 *
 * @param bus Bus to add the device to
 * @param dev Device to add
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t bus_add_device(struct bus *bus, struct device *dev);

/**
 * @brief Remove a device from a bus
 *
 * Unbinds the device from its current driver, if any, and removes
 * it from the bus device list.
 *
 * @pre @p dev is associated with @p bus.
 *
 * @param bus Bus from which to remove the device
 * @param dev Device to remove
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t bus_remove_device(struct bus *bus, struct device *dev);

/**
 * @brief Add a driver to a bus
 *
 * Associates a driver with the specified bus and attempts to match
 * it with devices already registered on that bus.
 *
 * For each compatible device that is not already bound to a driver,
 * initiates the device probing process.
 *
 * @pre @p bus is registered.
 * @pre @p drv is not already associated with a bus.
 *
 * @param bus Bus to add the driver to
 * @param drv Driver to add
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t bus_add_driver(struct bus *bus, struct driver *drv);

/**
 * @brief Get the global bus root object
 *
 * Returns the object under which all registered buses are attached.
 *
 * @return Pointer to the global bus root object
 */
struct object *bus_object(void);

/**
 * @brief Initialize the bus subsystem
 *
 * Initializes and registers the global bus root object in the
 * kernel object hierarchy.
 *
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t bus_system_init(void);

#endif