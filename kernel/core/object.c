#include <arch/irqflags.h>
#include <base/sections.h>
#include <base/stddef.h>
#include <kernel/error.h>
#include <kernel/object.h>
#include <klib/list.h>
#include <klib/refcount.h>
#include <klib/string.h>
#include <log/printk.h>

static struct object_ops root_object_ops = {

    /* release function is NULL because it will never be called */
    .release = NULL

};

static struct object root_object;

struct object *object_root(void) { return &root_object; }

int32_t __init object_system_init(void) {
  KERR_TRY(object_init(&root_object));

  root_object.name = "root";
  root_object.state = OBJECT_STATE_REGISTERED;
  root_object.ops = &root_object_ops;

  return KERR_OK;
}

/* Callback Adapter */
static void object_rc_free(struct refcount *rc) {
  struct object *obj = container_of(rc, struct object, rc);

  if (obj->ops && obj->ops->release)
    obj->ops->release(obj);
}

int32_t object_init(struct object *obj) {
  if (!obj)
    return -KERR_INVAL;

  obj->parent = NULL;
  list_init(&obj->children);
  list_node_init(&obj->sibling_node);

  obj->state = OBJECT_STATE_INITIALIZED;

  rc_init(&obj->rc, object_rc_free);

  return KERR_OK;
}

int32_t object_get(struct object *obj) {
  if (!obj)
    return -KERR_INVAL;

  arch_irqflags_t flags = arch_local_irq_save();

  if (obj->state == OBJECT_STATE_DYING) {
    arch_local_irq_restore(flags);
    return -KERR_BUSY;
  }

  rc_inc(&obj->rc);

  arch_local_irq_restore(flags);
  return KERR_OK;
}

int32_t object_put(struct object *obj) {
  if (!obj)
    return -KERR_INVAL;

  if (obj == &root_object)
    return -KERR_NOPERM;

  arch_irqflags_t flags = arch_local_irq_save();
  bool free = rc_dec_and_test(&obj->rc);
  arch_local_irq_restore(flags);

  if (free)
    rc_free(&obj->rc);

  return KERR_OK;
}

int32_t object_register(struct object *obj, struct object *parent) {
  if (!obj || !obj->name || !parent)
    return -KERR_INVAL;

  /* Acquire references */
  KERR_TRY(object_get(parent));

  int32_t err = object_get(obj);
  if (err)
    goto error_parent;

  arch_irqflags_t flags = arch_local_irq_save();

  if (obj->state != OBJECT_STATE_INITIALIZED) {
    err = -KERR_INVAL;
    goto error_locked;
  }

  /* The name must be unique under the same parent */
  struct list_node *node;
  list_for_each(node, &parent->children) {
    struct object *child = container_of(node, struct object, sibling_node);

    if (strcmp(obj->name, child->name) == 0) {
      err = -KERR_EXISTS;
      goto error_locked;
    }
  }

  obj->parent = parent;

  list_insert_back(&parent->children, &obj->sibling_node);

  obj->state = OBJECT_STATE_REGISTERED;

  arch_local_irq_restore(flags);

  pr_info("object: registered '%s' under '%s'\n", obj->name, parent->name);

  return KERR_OK;

error_locked:
  arch_local_irq_restore(flags);
  object_put(obj);

error_parent:
  object_put(parent);
  return err;
}

int32_t object_unregister(struct object *obj) {
  if (!obj)
    return -KERR_INVAL;

  if (obj == &root_object)
    return -KERR_NOPERM;

  struct object *parent;

  arch_irqflags_t flags = arch_local_irq_save();

  if (obj->state != OBJECT_STATE_REGISTERED || !obj->parent) {
    arch_local_irq_restore(flags);
    return -KERR_INVAL;
  }

  /* Children must be unregistered first */
  if (!list_empty(&obj->children)) {
    arch_local_irq_restore(flags);
    return -KERR_BUSY;
  }

  parent = obj->parent;

  /* Remove the object from the hierarchy */
  list_remove(&obj->sibling_node);

  obj->parent = NULL;
  obj->state = OBJECT_STATE_DYING;

  arch_local_irq_restore(flags);

  /*
   * Release the references acquired by object_register():
   *  - the reference keeping the object alive in the hierarchy
   *  - the reference keeping its parent alive
   */
  object_put(obj);
  object_put(parent);

  return KERR_OK;
}
