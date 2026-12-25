#ifndef KERNEL_OBJECT_H
#define KERNEL_OBJECT_H

/**
 * @file object.h
 * @brief Kernel object model
 */

#include <base/stdint.h>
#include <klib/list.h>
#include <klib/refcount.h>

struct object;

struct object_ops {
  void (*release)(struct object *obj);
};

enum object_state {
  /*
   * Structure initialized but not registered yet.
   */
  OBJECT_STATE_INITIALIZED = 0,

  /*
   * Object inserted into the hierarchy and accessible.
   */
  OBJECT_STATE_REGISTERED,

  /**
   * Object unregistration started.
   * New references are no longer accepted, but existing references
   * keep the object alive until its reference count reaches zero.
   */
  OBJECT_STATE_DYING
};

/**
 * @brief Kernel Object
 *
 * Represents a generic entity with hierarchical relationships,
 * reference counting management and type-specific operations.
 */
struct object {
  /*
   * Name used to identify an object.
   *
   * It must be unique under the same parent.
   * The name is assigned during object registration
   */
  const char *name;

  /* Hierarchy */
  struct object *parent;
  struct list children;
  struct list_node sibling_node;

  /* Lifetime */
  struct refcount rc;
  enum object_state state;

  /* Operations */
  const struct object_ops *ops;
};

/**
 * @brief Initialize a kernel object
 *
 * Initializes the object's hierarchy links, lifecycle state and
 * reference count.
 *
 * The initial reference is owned by the caller.
 * The name and ops fields remain unchanged to allow static configuration.
 *
 * @param obj Object to initialize
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t object_init(struct object *obj);

/**
 * @brief Acquire a reference to an object
 *
 * Increments the object's reference count, keeping it alive until
 * the corresponding reference is released.
 *
 * @param obj Object to reference
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t object_get(struct object *obj);

/**
 * @brief Release a reference to an object
 *
 * Decrements the object's reference count. When the count reaches zero,
 * the object's release callback is invoked.
 *
 * @param obj Object whose reference is being released
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t object_put(struct object *obj);

/**
 * @brief Initialize the kernel object system
 *
 * Initializes the root object and the global object hierarchy.
 *
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t object_system_init(void);

/**
 * @brief Get the root object
 *
 * Returns the root of the kernel object hierarchy.
 * The root object is permanent and cannot be released.
 *
 * @return Pointer to the root object
 */
struct object *object_root(void);

/**
 * @brief Register an object in the hierarchy
 *
 * Associates an initialized object with a parent and inserts it into
 * the parent's children list.
 *
 * The object and its parent acquire references to maintain their
 * respective lifetimes while the hierarchical relationship exists.
 *
 * The object's name must be set before registration and must be
 * unique among the parent's children.
 *
 * @param obj Object to register
 * @param parent Parent object
 * @return KERR_OK on success or a negative kernel error code
 */
int32_t object_register(struct object *obj, struct object *parent);

/**
 * @brief Unregisters an object from the object hierarchy.
 *
 * Removes the object from its parent's children list and transitions
 * it to OBJECT_STATE_DYING. Once unregistered, the object cannot be
 * registered again or acquire new references.
 *
 * The operation fails if the object still has registered children.
 *
 * Unregistration releases the references acquired by object_register()
 * for the parent-child relationship. The object remains alive as long
 * as other references exist. When its reference count reaches zero,
 * its release callback is invoked.
 *
 * @param obj Object to unregister
 * @return KERR_OK on success, or a negative error code
 */
int32_t object_unregister(struct object *obj);

/**
 * @brief Release function for statically allocated objects
 *
 * @param obj
 */
static inline void object_release_fn_static_alloc(struct object *obj) {
  (void)obj;
}

#endif