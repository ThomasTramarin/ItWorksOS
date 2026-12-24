#include <kernel/debug.h>
#include <klib/memory.h>
#include <klib/string.h>

size_t strlen(const char *str) {
  ASSERT(str != NULL);
  const char *s = str;

  while (*s)
    s++;

  return s - str;
}

int strcmp(const char *str1, const char *str2) {
  ASSERT(str1 != NULL);
  ASSERT(str2 != NULL);

  while (*str1 && (*str1 == *str2)) {
    str1++;
    str2++;
  }

  return (unsigned char)*str1 - (unsigned char)*str2;
}

int strncmp(const char *str1, const char *str2, size_t n) {
  ASSERT(str1 != NULL);
  ASSERT(str2 != NULL);

  while (n > 0 && *str1 && (*str1 == *str2)) {
    str1++;
    str2++;
    n--;
  }

  if (n == 0)
    return 0;

  return (unsigned char)*str1 - (unsigned char)*str2;
}

char *strcpy(char *dst, const char *src) {
  ASSERT(dst != NULL);
  ASSERT(src != NULL);

  size_t len =
      strlen(src) + 1; // +1 because strlen does not count the null terminator

  memcpy(dst, src, len);

  return dst;
}

char *strncpy(char *dst, const char *src, size_t n) {
  ASSERT(dst != NULL);
  ASSERT(src != NULL);

  char *ret = dst;

  // copy characters
  while (n && *src) {
    *dst++ = *src++;
    n--;
  }

  // fill with '\0'
  while (n--) {
    *dst++ = '\0';
  }

  return ret;
}

char *strchr(const char *str, int c) {
  ASSERT(str != NULL);

  while (*str) {
    if (*str == (char)c)
      return (char *)str;

    str++;
  }

  if ((char)c == '\0')
    return (char *)str;

  return NULL;
}

char *strrchr(const char *str, int c) {
  ASSERT(str != NULL);

  const char *last = NULL;

  while (*str) {
    if (*str == (char)c)
      last = str;

    str++;
  }

  if ((char)c == '\0')
    return (char *)str;

  return (char *)last;
}

char *strrev(char *str) {
  ASSERT(str != NULL);

  size_t len = strlen(str);

  for (size_t i = 0; i < len / 2; i++) {
    char tmp = str[i];
    str[i] = str[len - i - 1];
    str[len - i - 1] = tmp;
  }

  return str;
}