#include <arch/irqflags.h>
#include <base/sections.h>
#include <base/stddef.h>
#include <kernel/error.h>
#include <kernel/object.h>
#include <klib/list.h>
#include <klib/refcount.h>
#include <klib/string.h>
#include <log/printk.h>

static const struct object_ops root_object_ops = {.release = NULL};

static struct object root_object;

struct object *object_root(void) { return &root_object; }

int32_t __init object_system_init(void) {
  KERR_TRY(object_init(&root_object));

  root_object.name = "root";
  root_object.flags |= OBJECT_FLAG_PERMANENT;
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
  obj->flags = OBJECT_FLAG_NONE;

  rc_init(&obj->rc, object_rc_free);

  /* The caller owns the first strong reference */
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

  arch_irqflags_t flags = arch_local_irq_save();

  if (obj->state == OBJECT_STATE_REGISTERED && obj->rc.count == 1) {
    arch_local_irq_restore(flags);
    ASSERT(false);
    return -KERR_BUSY;
  }

  bool free = rc_dec_and_test(&obj->rc);
  arch_local_irq_restore(flags);

  if (free)
    rc_free(&obj->rc);

  return KERR_OK;
}

int32_t object_register(struct object *obj, struct object *parent) {
  if (!obj || !obj->name || !parent)
    return -KERR_INVAL;

  /* The parent acquires a strong reference to the child */
  int32_t err = object_get(obj);
  if (err)
    goto error;

  arch_irqflags_t flags = arch_local_irq_save();

  if (obj->state != OBJECT_STATE_INITIALIZED) {
    err = -KERR_INVAL;
    goto error_locked;
  }

  if (parent->state != OBJECT_STATE_REGISTERED) {
    err = -KERR_INVAL;
    goto error_locked;
  }

  /* The name must be unique under the same parent */
  struct list_node *node;
  list_for_each(node, &parent->children) {
    struct object *child = container_of(node, struct object, sibling_node);

    if (strcmp(obj->name, child->name) == 0) {
      err = -KERR_EXISTS;
      pr_warn("object: registration failed: '%s' already exists under '%s'",
              obj->name, parent->name);
      goto error_locked;
    }
  }

  /* Borrowed reference */
  obj->parent = parent;

  list_insert_back(&parent->children, &obj->sibling_node);

  obj->state = OBJECT_STATE_REGISTERED;

  arch_local_irq_restore(flags);

  pr_info("object: registered '%s' under '%s'\n", obj->name, parent->name);

  return KERR_OK;

error_locked:
  arch_local_irq_restore(flags);
error:
  object_put(obj);
  return err;
}

int32_t object_unregister(struct object *obj) {
  if (!obj)
    return -KERR_INVAL;

  if (obj->flags & OBJECT_FLAG_PERMANENT)
    return -KERR_NOPERM;

  arch_irqflags_t flags = arch_local_irq_save();

  if (obj->state != OBJECT_STATE_REGISTERED || !obj->parent) {
    arch_local_irq_restore(flags);
    return -KERR_INVAL;
  }

  /* Children must be unregistered first */
  if (!list_empty(&obj->children)) {
    pr_warn("object: unregistration failed: '%s' has registered children",
            obj->name);
    arch_local_irq_restore(flags);
    return -KERR_BUSY;
  }

  pr_info("object: unregistering '%s' from '%s'\n", obj->name,
          obj->parent->name);

  /* Remove the object from the hierarchy */
  list_remove(&obj->sibling_node);

  obj->parent = NULL;
  obj->state = OBJECT_STATE_DYING;

  arch_local_irq_restore(flags);

  /*
   * Release the reference the parent acquired with object_register()
   */
  object_put(obj);

  return KERR_OK;
}

static void object_tree_traverse(struct object *obj, unsigned int depth) {
  if (!obj)
    return;

  pr_info("%*s%s @ %p (refs=%u, state=%d)\n", depth * 2, "",
          obj->name ? obj->name : "(unnamed)", obj, obj->rc.count, obj->state);

  struct list_node *node;

  list_for_each(node, &obj->children) {
    struct object *child = container_of(node, struct object, sibling_node);

    object_tree_traverse(child, depth + 1);
  }
}

void object_tree_dump(void) {
  /*
   * Temporary synchronization for the current single-core stage
   */
  arch_irqflags_t flags = arch_local_irq_save();
  pr_info("Object tree:\n");
  object_tree_traverse(object_root(), 0);
  arch_local_irq_restore(flags);
}