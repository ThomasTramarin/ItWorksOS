#include <base/bit.h>
#include <base/stdbool.h>
#include <kernel/debug.h>
#include <klib/bitmap.h>

void bitmap_init(struct bitmap *bm, uint32_t *buffer, size_t nbits) {
  ASSERT(bm != NULL);
  ASSERT(buffer != NULL);
  ASSERT(nbits > 0);

  bm->data = buffer;
  bm->nbits = nbits;
  bm->nelems = BITMAP_ELEMS(nbits);
}

void bitmap_set(struct bitmap *bm, size_t bitpos) {
  ASSERT(bm != NULL);
  ASSERT(bm->data != NULL);
  ASSERT(bitpos < bm->nbits);

  bm->data[bitpos / BITMAP_BITS_PER_ELEM] |= BIT(bitpos % BITMAP_BITS_PER_ELEM);
}

void bitmap_clear(struct bitmap *bm, size_t bitpos) {
  ASSERT(bm != NULL);
  ASSERT(bm->data != NULL);
  ASSERT(bitpos < bm->nbits);

  bm->data[bitpos / BITMAP_BITS_PER_ELEM] &=
      ~BIT(bitpos % BITMAP_BITS_PER_ELEM);
}

bool bitmap_test(const struct bitmap *bm, size_t bitpos) {
  ASSERT(bm != NULL);
  ASSERT(bm->data != NULL);
  ASSERT(bitpos < bm->nbits);

  return (bm->data[bitpos / BITMAP_BITS_PER_ELEM] &
          BIT(bitpos % BITMAP_BITS_PER_ELEM)) != 0;
}

bool bitmap_find_zero(const struct bitmap *bm, size_t *bitpos) {
  ASSERT(bm != NULL);
  ASSERT(bm->data != NULL);
  ASSERT(bm->nbits > 0);

  for (size_t i = 0; i < (bm->nelems); i++) {
    uint32_t free = ~bm->data[i];

    if (free == 0)
      continue;

    for (size_t bit = 0; bit < BITMAP_BITS_PER_ELEM; bit++) {
      if (free & BIT(bit)) {

        size_t pos = i * BITMAP_BITS_PER_ELEM + bit;

        if (pos >= bm->nbits)
          return false;

        if (bitpos)
          *bitpos = pos;
        return true;
      }
    }
  }

  return false; // the bitmap is full
}