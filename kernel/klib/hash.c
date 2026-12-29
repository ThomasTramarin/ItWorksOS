#include <klib/hash.h>
#include <klib/string.h>

#define FNV1A32_OFFSET_BASIS 2166136261u
#define FNV1A32_PRIME 16777619u

uint32_t hash_fnv1a32(const void *data, size_t len) {
  const uint8_t *bytes = data;
  uint32_t hash = FNV1A32_OFFSET_BASIS;

  for (size_t i = 0; i < len; i++) {
    hash ^= bytes[i];
    hash *= FNV1A32_PRIME;
  }

  return hash;
}
