#ifndef TIME_CLOCKEVENT_H
#define TIME_CLOCKEVENT_H

#include <base/stdint.h>
#include <klib/list.h>

struct device;
struct clockevent;
struct clockevent_ops;

enum clockevent_mode {
  /**
   * @brief Clockevent disabled
   *
   * In this mode, the device will not invoke the event() callback.
   */
  CLOCKEVENT_MODE_DISABLED,

  /**
   * @brief Periodic event mode
   *
   * The device continuously triggers interrupts at a fixed interval specified
   * by start_periodic(), invoking event() periodically.
   */
  CLOCKEVENT_MODE_PERIODIC,

  /**
   * @brief One-shot event mode
   * The device triggers a single interrupt after a specified delay, then stops.
   */
  CLOCKEVENT_MODE_ONESHOT
};

/**
 * @brief Clock event abstraction
 *
 * Represents a device capable of generating scheduled timer events.
 * Hardware-specific drivers provide the implementation through clockevent_ops.
 */
struct clockevent {
  /**
   * @brief Clockevent name identifier
   */
  const char *name;

  /**
   * @brief Device providing this clockevent
   *
   * Pointer to the device associated with this clockevent.
   * The device must be registered in the kernel device model.
   *
   * On clockevent registration, the subsystem takes a reference to the
   * device with object_get() and releases it on unregistration with
   * object_put().
   */
  struct device *dev;

  /* PROPERTIES */

  /**
   * @brief Current clockevent mode
   *
   * Read-only from the caller's perspective.
   */
  enum clockevent_mode mode;

  /**
   * @brief Minimum supported event interval in nanoseconds
   *
   * The caller is responible for choosing an interval that is greater than or
   * equal this value. If the caller specifies a lower value, the function
   * returns -KERR_RANGE.
   */
  uint64_t min_delta_ns;

  /**
   * @brief Maximum supported event interval in nanoseconds
   *
   * The caller is responible for choosing an interval that is less than or
   * equal this value. If the caller specifies an higher value, the function
   * returns -KERR_RANGE.
   */
  uint64_t max_delta_ns;

  /* OPERATIONS */
  const struct clockevent_ops *ops;

  /**
   * @brief Callback invoked upon clockevent expiration
   *
   * Set by the time subsystem, not by the driver
   *
   * @param event Pointer to the clockevent that triggered the IRQ.
   */
  void (*event)(struct clockevent *event);

  struct list_node node;
};

struct clockevent_ops {
  /**
   * @brief Start periodic event generation
   *
   * Configures the hardware to generate interrupts every @p period_ns
   * nanoseconds. Each interrupt invokes the event() callback, so the caller
   * have to set it before calling this function.
   *
   * @param event Pointer to this clockevent instance
   * @param period_ns Target period in nanoseconds
   * @return KERR_OK on success, or negative error code
   */
  int32_t (*start_periodic)(struct clockevent *event, uint64_t period_ns);

  /**
   * @brief Start one-shot event generation
   *
   * Configures the hardware to generate a single interrupt after
   * @p delta_ns nanoseconds. The event() callback is invoked when the
   * timer expires, after which the clockevent enters disabled mode.
   *
   * @param event Pointer to this clockevent instance
   * @param delta_ns Delay in nanoseconds before the timer expires.
   * @return KERR_OK on success, or negative error code.
   */
  int32_t (*start_oneshot)(struct clockevent *event, uint64_t delta_ns);

  /**
   * @brief Stop event generation
   *
   * After invoking this function, the clockevent passes to disabled mode and
   * will not invoke the event() callback.
   *
   * @param event Pointer to this clockevent instance
   * @return KERR_OK on success, or negative error code
   */
  int32_t (*stop)(struct clockevent *event);
};

/**
 * @brief Register a clockevent
 *
 * Adds the clockevent to the list of registered clockevents.
 * The newly registered clockevent becomes the selected clockevent.
 * On registration, the subsystem takes a reference to the associated device
 * with object_get() and releases it on unregistration.
 *
 * @param event Pointer to the clockevent to register
 * @return KERR_OK on success, or a negative error code
 */
int32_t clockevent_register(struct clockevent *event);

/**
 * @brief Unregister a clockevent
 *
 * Removes the clockevent from the list of registered clockevents.
 * If the clockevent is currently selected, another registered clockevent
 * is selected, if available.
 * The reference to the associated device is released with object_put().
 *
 * @param event Pointer to the clockevent to unregister
 * @return KERR_OK on success, or a negative error code
 */
int32_t clockevent_unregister(struct clockevent *event);

/**
 * @brief Get the currently selected clockevent
 *
 * @return Pointer to the selected clockevent, or NULL if no clockevent
 *         has been registered yet
 */
struct clockevent *clockevent_get_selected(void);

#endif