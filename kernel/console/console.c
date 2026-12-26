#include <console/console.h>
#include <device/device.h>
#include <kernel/error.h>
#include <kernel/object.h>

/**
 * @brief Active console
 * Currently, the kernel supports only one console instance
 */
static struct console *active_con;

static bool console_valid(const struct console *con) {
  return con && con->ops && con->ops->write && con->ops->clear &&
         con->ops->set_cursor_position && con->ops->set_cursor_visible;
}

int32_t console_register(struct console *con) {
  if (!console_valid(con))
    return -KERR_INVAL;

  if (active_con)
    return -KERR_BUSY;

  /* Keep the owning device alive while this console is registered */
  if (con->dev)
    KERR_TRY(object_get(&con->dev->obj));

  active_con = con;

  return KERR_OK;
}

int32_t console_unregister(struct console *con) {
  if (!console_valid(con))
    return -KERR_INVAL;

  if (active_con != con)
    return -KERR_INVAL;

  active_con = NULL;

  if (con->dev)
    object_put(&con->dev->obj);

  return KERR_OK;
}

int32_t console_replace(struct console *con) {
  struct console *old;

  if (!console_valid(con))
    return -KERR_INVAL;

  if (active_con == con)
    return KERR_OK;

  /* Acquire the new device reference before realising the old one */
  if (con->dev)
    KERR_TRY(object_get(&con->dev->obj));

  old = active_con;
  active_con = con;

  if (old && old->dev)
    object_put(&old->dev->obj);

  return KERR_OK;
}

int32_t console_write(const char *buf, size_t len) {
  if (!active_con)
    return -KERR_NODEV;
  return active_con->ops->write(active_con, buf, len);
}

int32_t console_clear(void) {
  if (!active_con)
    return -KERR_NODEV;
  return active_con->ops->clear(active_con);
}

int32_t console_set_cursor_position(uint32_t x, uint32_t y) {
  if (!active_con)
    return -KERR_NODEV;
  return active_con->ops->set_cursor_position(active_con, x, y);
}

int32_t console_set_cursor_visible(bool visible) {
  if (!active_con)
    return -KERR_NODEV;
  return active_con->ops->set_cursor_visible(active_con, visible);
}