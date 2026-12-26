/*
 * Minimal VGA Text mode early console
 *
 * It only supports write operation.
 * Replaced by the actual console when the vga driver probe the device.
 */

#include <base/stddef.h>
#include <console/console.h>
#include <kernel/error.h>
#include <mm/layout.h>

#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_SIZE (VGA_WIDTH * VGA_HEIGHT)

static volatile uint16_t *vga = (volatile uint16_t *)PHYS_TO_VIRT(0xB8000);

static uint32_t pos;

static void early_vga_scroll(void) {
  for (uint32_t i = VGA_WIDTH; i < VGA_SIZE; i++)
    vga[i - VGA_WIDTH] = vga[i];

  for (uint32_t i = VGA_SIZE - VGA_WIDTH; i < VGA_SIZE; i++)
    vga[i] = 0x0720;

  pos = VGA_SIZE - VGA_WIDTH;
}

static int32_t early_vga_write(struct console *con, const char *buf,
                               size_t len) {
  if (!con || !buf)
    return -KERR_INVAL;

  for (size_t i = 0; i < len; i++) {
    char c = buf[i];

    if (c == '\n') {
      pos = ((pos / VGA_WIDTH) + 1) * VGA_WIDTH;
    } else {
      vga[pos++] = (uint16_t)(uint8_t)c | 0x0700;
    }

    if (pos >= VGA_SIZE)
      early_vga_scroll();
  }

  return KERR_OK;
}

static int32_t early_vga_nosup(void) { return -KERR_NOSUP; }

static int32_t early_vga_clear(struct console *con) {
  return early_vga_nosup();
}

static int32_t early_vga_set_cursor_position(struct console *con, uint32_t x,
                                             uint32_t y) {
  return early_vga_nosup();
}

static int32_t early_vga_set_cursor_visible(struct console *con, bool visible) {
  return early_vga_nosup();
}

static const struct console_ops con_ops = {
    .write = early_vga_write,
    .clear = early_vga_clear,
    .set_cursor_position = early_vga_set_cursor_position,
    .set_cursor_visible = early_vga_set_cursor_visible,
};

static struct console early_vga_console = {
    .name = "early-vga",
    .dev = NULL,
    .width = VGA_WIDTH,
    .height = VGA_HEIGHT,
    .ops = &con_ops,
};

void arch_early_console_init(void) { console_register(&early_vga_console); }
