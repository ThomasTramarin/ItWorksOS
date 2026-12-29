#ifndef KLIB_HASH_H
#define KLIB_HASH_H

#include <base/stddef.h>

uint32_t hash_fnv1a32(const void *data, size_t len);

#endif