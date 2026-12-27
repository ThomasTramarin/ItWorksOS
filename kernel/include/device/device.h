#ifndef DEVICE_DEVICE_H
#define DEVICE_DEVICE_H

#include <base/stddef.h>
#include <kernel/object.h>
#include <klib/list.h>

struct bus;
struct driver;

/**
 * @brief Generic device
 *
 * Represents a device registered in the kernel device model
 */
struct device {
  struct object obj;

  /**
   * @brief Device type
   *
   * Identifies the device family and can be used by the bus
   * to match the device with a compatible driver.
   *
   * The device instance name is stored in obj.name
   * (e.g. "ide0"), while type identifies its family
   * (e.g. "ide").
   */
  const char *type;

  /**
   * @brief Bus to which the device belongs
   *
   * NULL if the device is not managed by a bus
   */
  struct bus *bus;

  /**
   * @brief Driver currently bound to the device
   *
   * NULL if no driver is currently bound.
   */
  struct driver *driver;

  /**
   * @brief Driver private data
   *
   * Available for the bound driver to store device-specific data
   */
  void *driver_data;

  /**
   * @brief Intrusive node used to link the device into the bus device list
   */
  struct list_node bus_node;
};

/**
 * @brief Register a device in the kernel device model
 *
 * Registers the device as a child of the specified parent in the object
 * hierarchy.
 *
 * If the device belongs to a bus, it is also added to that bus, which attempts
 * to match it with a compatible driver.
 *
 * @pre @p dev has been initialized with device_init().
 * @pre @p dev->obj.name has been assigned.
 * @pre @p dev is not already registered.
 *
 * @param dev Device to register
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t device_register(struct device *dev, struct device *parent);

/**
 * @brief Unregister a device from the kernel device model
 *
 * Removes the device from its bus, if any, and unregisters its
 * embedded object from the object hierarchy.
 *
 * @param dev Device to unregister
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t device_unregister(struct device *dev);

/**
 * @brief Get the device root object
 *
 * Returns the root object of the device hierarchy. All devices without an
 * explicit parent are registered under this object.
 *
 * @return Pointer to the device root object
 */
struct object *device_object(void);

/**
 * @brief Initialize the device subsystem
 *
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t device_system_init(void);

/**
 * @brief Initialize a device
 *
 * Initializes the embedded kernel object and device-specific fields.
 * Resets the bus, driver and driver data pointers to NULL, and
 * initializes the bus node.
 *
 * @param dev Device to initialize
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t device_init(struct device *dev);

#endif