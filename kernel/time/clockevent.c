#include <device/device.h>
#include <kernel/error.h>
#include <kernel/object.h>
#include <klib/list.h>
#include <time/clockevent.h>

/**
 * @brief List of all registered clockevents
 */
static struct list clockevents = LIST_INIT(clockevents);

/**
 * @brief Currently selected clockevent
 *
 * Currently, the first registered clockevent is selected.
 * This will be extended with device rating-based selection.
 */
static struct clockevent *selected_clockevent = NULL;

static bool clockevent_valid(struct clockevent *event) {
  return event && event->name && event->dev && event->ops &&
         event->ops->start_periodic && event->ops->start_oneshot &&
         event->ops->stop && event->min_delta_ns <= event->max_delta_ns;
}

int32_t clockevent_register(struct clockevent *event) {
  if (!clockevent_valid(event))
    return -KERR_INVAL;

  if (event->dev->obj.state != OBJECT_STATE_REGISTERED)
    return -KERR_INVAL;

  struct list_node *node;

  list_for_each(node, &clockevents) {
    struct clockevent *entry = container_of(node, struct clockevent, node);

    if (entry == event)
      return -KERR_EXISTS;
  }

  KERR_TRY(object_get(&event->dev->obj));

  list_node_init(&event->node);
  list_insert_back(&clockevents, &event->node);

  selected_clockevent = event; // TODO: selection based on device rating

  return KERR_OK;
}

int32_t clockevent_unregister(struct clockevent *event) {
  if (!event)
    return -KERR_INVAL;

  struct list_node *node;
  bool found = false;

  list_for_each(node, &clockevents) {
    struct clockevent *entry = container_of(node, struct clockevent, node);

    if (entry == event) {
      found = true;
      break;
    }
  }

  if (!found)
    return -KERR_NODEV;

  list_remove(&event->node);

  if (selected_clockevent == event) {
    selected_clockevent = NULL;

    if (!list_empty(&clockevents)) {
      node = list_front(&clockevents);
      selected_clockevent = container_of(node, struct clockevent, node);
    }
  }

  object_put(&event->dev->obj);

  return KERR_OK;
}

struct clockevent *clockevent_get_selected(void) { return selected_clockevent; }