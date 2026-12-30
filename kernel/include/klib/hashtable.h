#ifndef KLIB_HASHTABLE_H
#define KLIB_HASHTABLE_H

#include <base/stdbool.h>
#include <base/stddef.h>
#include <base/stdint.h>
#include <klib/list.h>

struct hash_table {
  struct list *buckets;
  size_t nr_buckets;
  size_t count;
};

struct hash_node {
  struct list_node node;
  uint32_t hash;
};

typedef bool (*hash_compare_fn)(struct hash_node *node, void *arg);

/**
 * @brief Initialize a new hash table
 *
 * Initializes a hash table using a preallocated array of buckets.
 * Memory must be previously allocated (statically or dynamically).
 * The hash table does not handle memory allocation or deallocation.
 *
 * @param ht Hash table to initialize
 * @param buckets Array of buckets
 * @param nr_buckets Number of buckets
 */
void hash_table_init(struct hash_table *ht, struct list *buckets,
                     size_t nr_buckets);

/**
 * @brief Insert a node into a hash table
 *
 * The node must not already belong to a hash table.
 *
 * @param ht Hash table
 * @param node Node to insert
 * @param hash Precomputed hash value
 */
void hash_table_insert(struct hash_table *ht, struct hash_node *node,
                       uint32_t hash);

/**
 * @brief Remove a node from a hash table
 *
 * The node must belong to the specified hash table.
 *
 * @param ht Hash table
 * @param node Node to remove
 */
void hash_table_remove(struct hash_table *ht, struct hash_node *node);

/**
 * @brief Find a node in a hash table
 *
 * Searches the bucket corresponding to @p hash and compares
 * candidate nodes using @p compare.
 *
 * @param ht Hash table
 * @param hash Hash value of the searched key
 * @param compare Comparison callback
 * @param arg Additional comparison data
 *
 * @return Matching node or NULL if no match is found
 */
struct hash_node *hash_table_find(struct hash_table *ht, uint32_t hash,
                                  hash_compare_fn compare, void *arg);

/**
 * @brief Check whether a hash table is empty
 *
 * @param ht Hash table
 * @return true if the table contains no nodes, false otherwise
 */
bool hash_table_empty(const struct hash_table *ht);

/**
 * @brief Get the number of nodes in a hash table
 *
 * @param ht Hash table
 * @return Number of nodes
 */
size_t hash_table_count(const struct hash_table *ht);

#endif
