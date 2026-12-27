#include <arch/irqflags.h>
#include <base/assert.h>
#include <base/sections.h>
#include <config.h>
#include <kernel/error.h>
#include <klib/memory.h>
#include <klib/ringbuf.h>
#include <klib/string.h>
#include <log/backend.h>
#include <log/log.h>
#include <log/syslog.h>

STATIC_ASSERT(CONFIG_LOG_BUFFER_SIZE >= 2,
              "Syslog buffer must have at least 2 bytes");

STATIC_ASSERT((CONFIG_LOG_BUFFER_SIZE & (CONFIG_LOG_BUFFER_SIZE - 1)) == 0,
              "Syslog buffer size must be a power of 2");

// Logs Ring Buffer
static uint8_t syslog_storage[CONFIG_LOG_BUFFER_SIZE];
static ringbuf_t syslog_rb =
    RINGBUF_INIT(syslog_storage, CONFIG_LOG_BUFFER_SIZE);
static uint32_t sequence = 0; // current sequence number

int32_t backend_debugcon_init(void);
int32_t backend_console_init(void);

int32_t __init syslog_init(void) {
  int32_t ret;

  // registration of log backends
  ret = backend_console_init();
  if (ret < 0)
    return ret;

#ifdef CONFIG_QEMU_DEBUGCON
  ret = backend_debugcon_init();
  if (ret < 0)
    return ret;
#endif

  return KERR_OK;
}

static bool syslog_make_room(size_t required) {
  if (required > CONFIG_LOG_BUFFER_SIZE)
    return false;

  while (ringbuf_available(&syslog_rb) < required) {
    struct log_record_header oldest;

    // Read the oldest record header.
    if (ringbuf_peek_read(&syslog_rb, (uint8_t *)&oldest, sizeof(oldest)) !=
        sizeof(oldest))
      return false;

    // Validate the record size.
    if (oldest.length > CONFIG_LOG_BUFFER_SIZE - sizeof(oldest))
      return false;

    size_t oldest_size = sizeof(oldest) + oldest.length;

    if (oldest_size > ringbuf_len(&syslog_rb))
      return false;

    // Discard the entire oldest record.
    if (ringbuf_discard(&syslog_rb, oldest_size) != oldest_size)
      return false;
  }

  return true;
}

int32_t syslog_write(enum log_level level, const char *str) {
  if (!str)
    return -KERR_INVAL;

  if (level < CONFIG_LOG_LEVEL)
    return KERR_OK;

  size_t msg_len = strlen(str);

  /*
   * Normalize the string
   *
   * Currently there are multiple calls to pr_* functions with a '\n' character
   * at the end.
   * This condition prevents the log subsystem from saving the new
   * line information inside a log record, because the log presentation is
   * demanded to log backends.
   * New log messages should not include a trailing newline.
   * This normalization is maintained for backward compatibility while
   * existing log calls are gradually updated.
   */
  if (msg_len > 0 && str[msg_len - 1] == '\n')
    msg_len--;

  /*
   * The message cannot be empty
   */
  if (msg_len == 0)
    return -KERR_INVAL;

  struct log_record_header header = {
      .level = level,
      .length = msg_len,
  };

  // Check whether the record can fit in the history buffer.
  if (msg_len > CONFIG_LOG_BUFFER_SIZE - sizeof(header))
    return -KERR_NOSPC;

  size_t record_len = sizeof(header) + msg_len;

  arch_irqflags_t flags = arch_local_irq_save();

  header.seq = sequence;

  int32_t ret;

  if (!syslog_make_room(record_len)) {
    ret = -KERR_NOSPC;
    goto out;
  }

  // Store the record.
  if (!ringbuf_write(&syslog_rb, (const uint8_t *)&header, sizeof(header))) {
    ret = -KERR_NOSPC;
    goto out;
  }

  if (!ringbuf_write(&syslog_rb, (const uint8_t *)str, msg_len)) {
    ret = -KERR_NOSPC;
    goto out;
  }

  sequence++;
  ret = KERR_OK;

out:
  arch_local_irq_restore(flags);

  if (ret < 0)
    return ret;

  struct log_record dispatch_record = {
      .hdr = header,
      .message = str,
  };

  (void)log_backend_dispatch(&dispatch_record);

  return KERR_OK;
}

size_t syslog_len(void) {
  arch_irqflags_t flags = arch_local_irq_save();
  size_t len = ringbuf_len(&syslog_rb);
  arch_local_irq_restore(flags);

  return len;
}

const char *log_level_to_string(enum log_level level) {
  switch (level) {
  case LOG_DEBUG:
    return "DEBUG";
  case LOG_INFO:
    return "INFO";
  case LOG_WARN:
    return "WARN";
  case LOG_ERROR:
    return "ERROR";
  case LOG_FATAL:
    return "FATAL";
  default:
    return "UNKNOWN";
  }
}