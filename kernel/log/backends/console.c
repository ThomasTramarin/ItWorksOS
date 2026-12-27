#include <base/sections.h>
#include <console/console.h>
#include <kernel/error.h>
#include <klib/printf.h>
#include <log/backend.h>
#include <log/syslog.h>

static int32_t backend_console_write(const struct log_record *record) {
  int32_t ret;

  if (!record || !record->message)
    return -KERR_INVAL;

  char prefix[16];

  int prefix_len = snprintf(prefix, sizeof(prefix), "[%*s] ", -5,
                            log_level_to_string(record->hdr.level));

  ret = console_write(prefix, prefix_len);
  if (ret < 0)
    return ret;

  ret = console_write(record->message, record->hdr.length);
  if (ret < 0)
    return ret;

  return console_write("\n", 1);
}

static struct log_backend backend_console = {.name = "console",
                                             .write = backend_console_write};

int32_t __init backend_console_init(void) {
  return log_backend_register(&backend_console);
}