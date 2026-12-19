#ifndef KLIB_LIST_H
#define KLIB_LIST_H

#include <base/stdbool.h>
#include <base/stddef.h>
#include <base/stdint.h>
#include <kernel/debug.h>

/*
 * Intrusive circular doubly-linked list implementation
 *
 * DESIGN:
 *
 * - Each element embeds a struct list_node in its containing structure
 * - Lists use a circular doubly-linked structure with an embedded sentinel
 * - The sentinel represents the list head and is not a data element
 * - An empty list has both head.next and head.prev pointing to the sentinel
 *
 * NODE STATE:
 *
 * - Uninitialized: pointer values are indeterminate
 * - Detached: next == NULL && prev == NULL
 * - Linked: both next and prev are non-NULL
 *
 * USAGE:
 *
 * - New nodes must be initialized with list_node_init() before insertion
 * - list_remove() and list_replace() automatically detach the old node
 * - A node can belong to only one list at a time. Multiple membership
 *   require separate list_node members in the containing structure
 *
 * CONSTRAINTS:
 *
 * - List operations provide no synchronization. Callers must protect
 *   concurrent accesses when necessary
 * - Lists do not manage the lifetime or memory ownership of their elements
 */

struct list_node {
  struct list_node *next;
  struct list_node *prev;
};

/**
 * @brief Initialize a detached list node
 *
 * @param node Node to initialize
 *
 * @post node is not linked to any list
 */
static inline void list_node_init(struct list_node *node) {
  ASSERT(node != NULL);

  node->next = NULL;
  node->prev = NULL;
}

struct list {
  struct list_node head; // sentinel node
};

/**
 * @brief Static initializer for an empty list
 *
 * @param name Name of the list structure
 */
#define LIST_INIT(name)                                                        \
  {                                                                            \
    .head = {.next = &(name).head, .prev = &(name).head}                       \
  }

/**
 * @brief Initialize an empty list
 *
 * @param list
 */
static inline void list_init(struct list *list) {
  ASSERT(list != NULL);

  list->head.next = &list->head;
  list->head.prev = &list->head;
}

/**
 * @brief Check whether a list is empty
 *
 * @param list
 * @return true if contains no nodes, false otherwise
 */
static inline bool list_empty(struct list *list) {
  ASSERT(list != NULL);

  return list->head.next == &list->head;
}

/**
 * @brief Return the first none in a list
 *
 * @param list
 * @return First node, or NULL if the list is empty
 */
static inline struct list_node *list_front(struct list *list) {
  ASSERT(list != NULL);

  return list_empty(list) ? NULL : list->head.next;
}

/**
 * @brief Return the last none in a list
 *
 * @param list
 * @return Last node, or NULL if the list is empty
 */
static inline struct list_node *list_back(struct list *list) {
  ASSERT(list != NULL);

  return list_empty(list) ? NULL : list->head.prev;
}

/**
 * @brief Insert a node immediately after another node
 *
 * @param node Existing node after which to insert
 * @param new Node to insert
 *
 * @pre node must be linked to a valid list
 * @pre new must not be linked to another list
 */
static inline void list_insert_after(struct list_node *node,
                                     struct list_node *new) {
  ASSERT(node != NULL);
  ASSERT(new != NULL);
  ASSERT(node->next != NULL);
  ASSERT(node->prev != NULL);
  ASSERT(new->next == NULL);
  ASSERT(new->prev == NULL);

  new->prev = node;
  new->next = node->next;

  node->next->prev = new;
  node->next = new;
}

/**
 * @brief Insert a node immediately before another node
 *
 * @param node Existing node before which to insert
 * @param new Node to insert
 *
 * @pre node must be linked to a valid list
 * @pre new must not be linked to another list
 */
static inline void list_insert_before(struct list_node *node,
                                      struct list_node *new) {
  ASSERT(node != NULL);
  ASSERT(new != NULL);
  ASSERT(node->next != NULL);
  ASSERT(node->prev != NULL);
  ASSERT(new->next == NULL);
  ASSERT(new->prev == NULL);

  new->next = node;
  new->prev = node->prev;

  node->prev->next = new;
  node->prev = new;
}

/**
 * @brief Remove a node from a list
 *
 * @param node Node to remove
 *
 * @pre node must be linked to a list
 * @post node is no longer linked to any list
 */
static inline void list_remove(struct list_node *node) {
  ASSERT(node != NULL);
  ASSERT(node->next != NULL);
  ASSERT(node->prev != NULL);
  ASSERT(node->next->prev == node);
  ASSERT(node->prev->next == node);

  node->prev->next = node->next;
  node->next->prev = node->prev;

  node->next = NULL;
  node->prev = NULL;
}

/**
 * @brief Insert a node at the front of a list (after head sentinel)
 *
 * @param list
 * @param node Node to insert
 *
 * @pre node must not be linked to another list
 */
static inline void list_insert_front(struct list *list,
                                     struct list_node *node) {
  ASSERT(list != NULL);
  ASSERT(node != NULL);

  list_insert_after(&list->head, node);
}

/**
 * @brief Insert a node at the back of a list (before head sentinel)
 *
 * @param list
 * @param node Node to insert
 *
 * @pre node must not be linked to another list
 */
static inline void list_insert_back(struct list *list, struct list_node *node) {
  ASSERT(list != NULL);
  ASSERT(node != NULL);

  list_insert_before(&list->head, node);
}

/**
 * @brief Remove and return the first node from a list
 *
 * @param list
 * @return First node, or NULL if the list is empty
 */
static inline struct list_node *list_pop_front(struct list *list) {
  ASSERT(list != NULL);

  if (list_empty(list))
    return NULL;

  struct list_node *node = list->head.next;

  list_remove(node);

  return node;
}

/**
 * @brief Remove and return the last node from a list
 *
 * @param list
 * @return Last node, or NULL if the list is empty
 */
static inline struct list_node *list_pop_back(struct list *list) {
  ASSERT(list != NULL);

  if (list_empty(list))
    return NULL;

  struct list_node *node = list->head.prev;

  list_remove(node);

  return node;
}

/**
 * @brief Replace a node in a list with another node
 *
 * @param old_node Node currently linked to the list
 * @param new_node Node to insert in its place
 *
 * @pre old_node must be linked to a list
 * @pre new_node must not be linked to a list
 */
static inline void list_replace(struct list_node *old_node,
                                struct list_node *new_node) {
  ASSERT(old_node != NULL);
  ASSERT(new_node != NULL);
  ASSERT(old_node->next != NULL);
  ASSERT(old_node->prev != NULL);
  ASSERT(old_node->next->prev == old_node);
  ASSERT(old_node->prev->next == old_node);
  ASSERT(new_node->next == NULL);
  ASSERT(new_node->prev == NULL);

  new_node->prev = old_node->prev;
  new_node->next = old_node->next;

  old_node->prev->next = new_node;
  old_node->next->prev = new_node;

  old_node->next = NULL;
  old_node->prev = NULL;
}

/**
 * @brief Iterate over each node in the list from front to back
 * @param node Current node
 * @param list List to iterate
 */
#define list_for_each(node, list)                                              \
  for ((node) = (list)->head.next; node != &(list)->head; (node) = (node)->next)

/**
 * @brief Iterate over each node in the list while allowing removal
 *
 * Stores the next node before executing the loop body
 * so that the current node can be removed safely
 *
 * @param node Current node
 * @param next Temporary node used to store the next node
 * @param list List to iterate
 */
#define list_for_each_safe(node, next, list)                                   \
  for ((node) = (list)->head.next, (next) = (node)->next;                      \
       (node) != &(list)->head; (node) = (next), (next) = (node)->next)

#endif
