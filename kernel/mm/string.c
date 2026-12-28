#include <kernel/error.h>
#include <klib/memory.h>
#include <klib/string.h>
#include <mm/kheap.h>

char *kstrdup(const char *str) {
  if (!str)
    return KERR_PTR(-KERR_INVAL);

  size_t len = strlen(str) + 1;

  char *dup = kmalloc(len);
  KERR_PTR_TRY(dup);

  memcpy(dup, str, len);

  return dup; // ownership is transferred to the caller
}

int32_t kstrfree(const char *str) { return kfree((void *)str); }