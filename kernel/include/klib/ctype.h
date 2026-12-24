
#ifndef KLIB_CTYPE_H
#define KLIB_CTYPE_H

/*
 * Character classification (ASCII)
 */

static inline int isdigit(int c) { return c >= '0' && c <= '9'; }

static inline int islower(int c) { return c >= 'a' && c <= 'z'; }

static inline int isupper(int c) { return c >= 'A' && c <= 'Z'; }

static inline int isalpha(int c) { return islower(c) || isupper(c); }

static inline int isalnum(int c) { return isalpha(c) || isdigit(c); }

static inline int isxdigit(int c) {
  return isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static inline int isspace(int c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' ||
         c == '\r';
}

static inline int isprint(int c) { return c >= 0x20 && c <= 0x7E; }

static inline int isgraph(int c) { return c >= 0x21 && c <= 0x7E; }

static inline int iscntrl(int c) {
  return (c >= 0x00 && c <= 0x1F) || c == 0x7F;
}

static inline int ispunct(int c) { return isgraph(c) && !isalnum(c); }

/*
 * Character conversion
 */

static inline int tolower(int c) { return isupper(c) ? c + ('a' - 'A') : c; }

static inline int toupper(int c) { return islower(c) ? c - ('a' - 'A') : c; }

#endif
