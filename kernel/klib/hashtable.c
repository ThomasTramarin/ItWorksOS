#include <kernel/debug.h>
#include <klib/hashtable.h>

void hash_table_init(struct hash_table *ht, struct list *buckets,
                     size_t nr_buckets) {
  ASSERT(ht != NULL);
  ASSERT(buckets != NULL);
  ASSERT(nr_buckets > 0);

  for (size_t i = 0; i < nr_buckets; i++)
    list_init(&buckets[i]);

  ht->buckets = buckets;
  ht->nr_buckets = nr_buckets;
  ht->count = 0;
}

void hash_table_insert(struct hash_table *ht, struct hash_node *node,
                       uint32_t hash) {
  ASSERT(ht != NULL);
  ASSERT(ht->buckets != NULL);
  ASSERT(ht->nr_buckets > 0);
  ASSERT(node != NULL);

  size_t index = hash % ht->nr_buckets;

  node->hash = hash;
  list_insert_back(&ht->buckets[index], &node->node);

  ht->count++;
}

void hash_table_remove(struct hash_table *ht, struct hash_node *node) {
  ASSERT(ht != NULL);
  ASSERT(ht->buckets != NULL);
  ASSERT(node != NULL);
  ASSERT(ht->count > 0);

  list_remove(&node->node);
  ht->count--;
}

struct hash_node *hash_table_find(struct hash_table *ht, uint32_t hash,
                                  hash_compare_fn compare, void *arg) {
  ASSERT(ht != NULL);
  ASSERT(ht->buckets != NULL);
  ASSERT(ht->nr_buckets > 0);
  ASSERT(compare != NULL);

  size_t index = hash % ht->nr_buckets;
  struct list_node *pos;

  list_for_each(pos, &ht->buckets[index]) {
    struct hash_node *node = container_of(pos, struct hash_node, node);

    if (node->hash != hash)
      continue;

    if (compare(node, arg))
      return node;
  }

  return NULL;
}

bool hash_table_empty(const struct hash_table *ht) {
  ASSERT(ht != NULL);

  return ht->count == 0;
}

size_t hash_table_count(const struct hash_table *ht) {
  ASSERT(ht != NULL);

  return ht->count;
}
