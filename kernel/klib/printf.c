#include <base/stdarg.h>
#include <base/stdbool.h>
#include <base/stddef.h>
#include <klib/conv.h>
#include <klib/ctype.h>
#include <klib/math.h>
#include <klib/memory.h>
#include <klib/printf.h>
#include <klib/string.h>
#include <limits.h>

struct printf_buffer {
  char *buf;
  size_t size;
  size_t pos;
  size_t total;
};

enum printf_state {
  PRINTF_STATE_TEXT,
  PRINTF_STATE_SPECIFIER,
  PRINTF_STATE_WIDTH,
  PRINTF_STATE_LENGTH,
  PRINTF_STATE_CONVERSION,
};

enum printf_length {
  PRINTF_LEN_DEFAULT,
  PRINTF_LEN_HH,
  PRINTF_LEN_H,
  PRINTF_LEN_L,
  PRINTF_LEN_LL,
  PRINTF_LEN_Z,
};

struct printf_parser {
  enum printf_state state;
  enum printf_length length;

  int width;
  bool dynamic_width;

  const char *spec_start;
};

static void buffer_putc(struct printf_buffer *b, char c) {
  // write a maximum of size - 1 characters
  if (b->size > 0 && b->pos < b->size - 1)
    b->buf[b->pos++] = c;

  b->total++;
}

static void buffer_puts(struct printf_buffer *b, const char *str) {
  while (*str)
    buffer_putc(b, *str++);
}

static void buffer_repeat(struct printf_buffer *b, char c, size_t count) {
  if (count == 0)
    return;

  if (b->size > 0 && b->pos < b->size - 1) {
    size_t avail = (b->size - 1) - b->pos;
    size_t n = count < avail ? count : avail;
    memset(b->buf + b->pos, (unsigned char)c, n);
    b->pos += n;
  }

  b->total += count;
}

static void buffer_finish(struct printf_buffer *b) {
  if (b->size > 0)
    b->buf[b->pos] = '\0';
}

/*
 * Format a field with optional width
 */
static void format_field(struct printf_buffer *b, const char *str, size_t len,
                         int width) {
  bool left = width < 0;
  size_t padding = 0;
  size_t abs_width = (size_t)abs_i32(width);

  if (abs_width > len)
    padding = abs_width - len;

  if (!left)
    buffer_repeat(b, ' ', padding);

  if (len > 0 && b->size > 0 && b->pos < b->size - 1) {
    size_t avail = (b->size - 1) - b->pos;
    size_t n = len < avail ? len : avail;
    memcpy(b->buf + b->pos, str, n);
    b->pos += n;
  }
  b->total += len;

  if (left)
    buffer_repeat(b, ' ', padding);
}

static void format_string(struct printf_buffer *b, const char *str, int width) {
  if (!str)
    str = "(null)";

  format_field(b, str, strlen(str), width);
}

static void format_char(struct printf_buffer *b, char c, int width) {
  format_field(b, &c, 1, width);
}

static bool length_is_64bit(enum printf_length length) {
  return length == PRINTF_LEN_LL ||
         (sizeof(size_t) == 8 && length == PRINTF_LEN_Z) ||
         (sizeof(long) == 8 && length == PRINTF_LEN_L);
}

static void lowercase_hex(char *str, size_t len) {
  for (size_t i = 0; i < len; i++) {
    if (isxdigit((unsigned char)str[i]))
      str[i] = (char)tolower((unsigned char)str[i]);
  }
}

/*
 * Read an unsigned argument
 */
static uint64_t get_unsigned_arg(va_list *args, enum printf_length length) {
  switch (length) {
  case PRINTF_LEN_HH:
    return (unsigned char)va_arg(*args, int);
  case PRINTF_LEN_H:
    return (unsigned short)va_arg(*args, int);
  case PRINTF_LEN_L:
    return (uint64_t)va_arg(*args, unsigned long);
  case PRINTF_LEN_LL:
    return (uint64_t)va_arg(*args, unsigned long long);
  case PRINTF_LEN_Z:
    return (uint64_t)va_arg(*args, size_t);
  default:
    return (uint64_t)va_arg(*args, unsigned int);
  }
}

/*
 * Read a signed argument
 */
static int64_t get_signed_arg(va_list *args, enum printf_length length) {
  switch (length) {
  case PRINTF_LEN_HH:
    return (signed char)va_arg(*args, int);
  case PRINTF_LEN_H:
    return (short)va_arg(*args, int);
  case PRINTF_LEN_L:
    return (int64_t)va_arg(*args, long);
  case PRINTF_LEN_LL:
    return (int64_t)va_arg(*args, long long);
  case PRINTF_LEN_Z:
    return (int64_t)va_arg(*args, ptrdiff_t);
  default:
    return (int64_t)va_arg(*args, int);
  }
}

/*
 * Reset parser for the next format specifier
 */
static void parser_reset(struct printf_parser *p) {
  p->state = PRINTF_STATE_TEXT;
  p->length = PRINTF_LEN_DEFAULT;
  p->width = 0;
  p->dynamic_width = false;
  p->spec_start = NULL;
}

/*
 * Parse a length modifier
 *
 * Called from PRINTF_STATE_LENGTH
 */
static void parser_parse_length(struct printf_parser *p, const char **fmt) {
  if (**fmt == 'h') {
    (*fmt)++;
    if (**fmt == 'h') {
      (*fmt)++;
      p->length = PRINTF_LEN_HH;
    } else {
      p->length = PRINTF_LEN_H;
    }
  } else if (**fmt == 'l') {
    (*fmt)++;
    if (**fmt == 'l') {
      (*fmt)++;
      p->length = PRINTF_LEN_LL;
    } else {
      p->length = PRINTF_LEN_L;
    }
  } else if (**fmt == 'z') {
    (*fmt)++;
    p->length = PRINTF_LEN_Z;
  }
}

/*
 * Handle a completed conversion
 */
static void parser_convert(struct printf_buffer *b, struct printf_parser *p,
                           char conversion, va_list *args) {
  char tmp[CONV_MAX_CHARS_64_BASE_2 + 2];
  int32_t len = 0;

  switch (conversion) {
  case '%':
    format_char(b, '%', p->width);
    break;

  case 'c':
    format_char(b, (char)va_arg(*args, int), p->width);
    break;

  case 's':
    format_string(b, va_arg(*args, const char *), p->width);
    break;

  case 'd':
  case 'i': {
    int64_t value = get_signed_arg(args, p->length);
    len = length_is_64bit(p->length)
              ? conv_itoa64(value, tmp, sizeof(tmp), CONV_BASE_10)
              : conv_itoa32((int32_t)value, tmp, sizeof(tmp), CONV_BASE_10);

    if (len > 0)
      format_field(b, tmp, (size_t)len, p->width);
    break;
  }

  case 'u':
  case 'b':
  case 'x':
  case 'X':
  case 'o': {
    uint64_t value = get_unsigned_arg(args, p->length);
    uint8_t base = (conversion == 'b')   ? CONV_BASE_2
                   : (conversion == 'o') ? CONV_BASE_8
                   : (conversion == 'u') ? CONV_BASE_10
                                         : CONV_BASE_16;

    len = length_is_64bit(p->length)
              ? conv_utoa64(value, tmp, sizeof(tmp), base)
              : conv_utoa32((uint32_t)value, tmp, sizeof(tmp), base);

    if (len > 0) {
      if (base == CONV_BASE_16 && conversion == 'x')
        lowercase_hex(tmp, (size_t)len);
      format_field(b, tmp, (size_t)len, p->width);
    }
    break;
  }

  case 'p': {
    uintptr_t value = (uintptr_t)va_arg(*args, void *);
    memcpy(tmp, "0x", 2);
    len = (sizeof(uintptr_t) == 8) ? conv_utoa64((uint64_t)value, tmp + 2,
                                                 sizeof(tmp) - 2, CONV_BASE_16)
                                   : conv_utoa32((uint32_t)value, tmp + 2,
                                                 sizeof(tmp) - 2, CONV_BASE_16);
    if (len > 0) {
      lowercase_hex(tmp + 2, (size_t)len);
      format_field(b, tmp, (size_t)len + 2, p->width);
    }
    break;
  }

  default: {
    /*
     * Unsupported conversion:
     * preserve the original format sequence.
     */
    buffer_putc(b, '%');

    if (p->dynamic_width) {
      buffer_putc(b, '*');
    } else {
      const char *s = p->spec_start + 1;
      while (*s && s < p->spec_start + 1 + 16)
        buffer_putc(b, *s++);
    }

    buffer_putc(b, conversion);
    break;
  }
  }
}

int vsnprintf(char *buf, size_t size, const char *fmt, va_list args) {
  struct printf_buffer b = {
      .buf = buf,
      .size = buf ? size : 0,
      .pos = 0,
      .total = 0,
  };

  struct printf_parser p;
  parser_reset(&p);

  if (!fmt) {
    buffer_finish(&b);
    return 0;
  }

  while (true) {
    char c = *fmt;

    switch (p.state) {
    case PRINTF_STATE_TEXT:
      if (c == '\0')
        goto done;

      if (c == '%') {
        p.spec_start = fmt;
        p.state = PRINTF_STATE_SPECIFIER;
      } else {
        buffer_putc(&b, c);
      }

      fmt++;
      break;

    /*
     * Beginning of a format specifier
     */
    case PRINTF_STATE_SPECIFIER:
      if (c == '\0') {
        buffer_putc(&b, '%');
        goto done;
      }

      if (c == '*') {
        p.dynamic_width = true;
        fmt++;
        p.state = PRINTF_STATE_LENGTH;
      } else if (isdigit((unsigned char)c)) {
        p.state = PRINTF_STATE_WIDTH;
      } else {
        p.state = PRINTF_STATE_LENGTH;
      }
      break;

    /*
     * Parse numeric width
     */
    case PRINTF_STATE_WIDTH:
      if (isdigit(c)) {
        int digit = c - '0';

        if (p.width <= (INT_MAX - digit) / 10)
          p.width = p.width * 10 + digit;

        fmt++;
      } else {
        p.state = PRINTF_STATE_LENGTH;
      }
      break;

    /*
     * Parse length modifier
     */
    case PRINTF_STATE_LENGTH:
      parser_parse_length(&p, &fmt);

      /*
       * Width argument must be consumed before the value
       */
      if (p.dynamic_width)
        p.width = va_arg(args, int);

      p.state = PRINTF_STATE_CONVERSION;
      break;

    /*
     * Process conversion
     */
    case PRINTF_STATE_CONVERSION:
      if (c == '\0') {
        buffer_puts(&b, p.spec_start);
        goto done;
      }

      parser_convert(&b, &p, c, &args);

      fmt++;
      parser_reset(&p);
      break;
    }
  }

done:
  buffer_finish(&b);
  return (int)b.total;
}

int snprintf(char *buf, size_t size, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);

  int ret = vsnprintf(buf, size, fmt, args);

  va_end(args);

  return ret;
}