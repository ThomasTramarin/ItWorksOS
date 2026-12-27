/*
 * Build Configuration
 *  CONFIG_QEMU_DEBUGCON
 */

#include <arch/port.h>
#include <base/sections.h>
#include <config.h>
#include <kernel/error.h>
#include <klib/printf.h>
#include <log/backend.h>
#include <log/syslog.h>

#define DEBUGCON_PORT 0xE9

static int32_t backend_debugcon_write(const struct log_record *record) {
  if (!record || !record->message)
    return -KERR_INVAL;

  char prefix[16];

  int32_t prefix_len = snprintf(prefix, sizeof(prefix), "[%*s] ", -5,
                                log_level_to_string(record->hdr.level));

  if (prefix_len < 0)
    return prefix_len;

  for (int32_t i = 0; i < prefix_len; i++)
    arch_port_write8(DEBUGCON_PORT, prefix[i]);

  for (size_t i = 0; i < record->hdr.length; i++)
    arch_port_write8(DEBUGCON_PORT, record->message[i]);

  arch_port_write8(DEBUGCON_PORT, '\n');

  return KERR_OK;
}

static struct log_backend backend_debugcon = {
    .name = "debugcon",
    .write = backend_debugcon_write,
};

int32_t __init backend_debugcon_init(void) {
  return log_backend_register(&backend_debugcon);
}
