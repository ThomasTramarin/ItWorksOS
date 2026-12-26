#include <arch/irqflags.h>
#include <arch/stacktrace.h>
#include <asm/stacktrace.h>
#include <base/align.h>
#include <base/assert.h>
#include <base/bit.h>
#include <base/sections.h>
#include <base/stddef.h>
#include <base/stdint.h>
#include <config.h>
#include <kernel/error.h>
#include <kernel/symbols.h>
#include <klib/list.h>
#include <klib/memory.h>
#include <log/printk.h>
#include <mm/layout.h>
#include <mm/pmm.h>

/**
 * @brief Kernel Heap Implementation
 *
 * This memory allocator is suitable for small/medium kernel allocations.
 * The heap lives within the LowMem area, so returned pointers
 * are always mapped into the kernel LowMem virtual space.
 *
 * The allocated memory is both physically and virtually contiguous.
 *
 * The implementation used an explicit free list.
 *
 * Block structure:
 *
 *   +-------------------------+
 *   | Header (16 bytes)       |
 *   +-------------------------|
 *   | Payload + Padding       |
 *   | (4-byte aligned)        |
 *   +-------------------------|
 *   | Footer (4 bytes)        |
 *   +-------------------------|
 *
 * Current implementation limitations:
 *  - The heap is limited to the available LowMem physical address space
 *  - Heap growth requires physically contiguous pages
 *
 * Due to these limitations, the current heap allocates 256 physical frames
 * (1 MiB), which is more than sufficient for the current kernel stage.
 * Heap growth is not currently supported.
 */

#ifdef CONFIG_KHEAP_TRACE

STATIC_ASSERT(CONFIG_KHEAP_TRACE_EVENTS > 0 &&
                  (CONFIG_KHEAP_TRACE_EVENTS &
                   (CONFIG_KHEAP_TRACE_EVENTS - 1)) == 0,
              "CONFIG_KHEAP_TRACE_EVENTS must be a power of two");
STATIC_ASSERT(CONFIG_STACKTRACE == 1,
              "CONFIG_KHEAP_TRACE_FRAMES requires CONFIG_STACKTRACE");

typedef uint32_t kheap_alloc_id_t;

enum kheap_trace_operation {
  KHEAP_TRACE_ALLOC,
  KHEAP_TRACE_FREE,
};

struct kheap_trace_event {
  kheap_alloc_id_t alloc_id;
  uintptr_t address;
  size_t size;
  enum kheap_trace_operation operation;
  uint8_t nr_frames;
  uintptr_t frames[CONFIG_KHEAP_TRACE_FRAMES];
};

struct kheap_trace {
  struct kheap_trace_event events[CONFIG_KHEAP_TRACE_EVENTS];

  size_t head;
  size_t count;
};

static struct kheap_trace trace;
static kheap_alloc_id_t next_alloc_id = 1;

#endif

#define KHEAP_PADDING_ALIGN 4

enum kheap_flags {
  KHEAP_FLAG_ALLOC = BIT(0), /* 1 = allocated, 0 = free */
};

struct kheap_header {
  size_t size; /* The size of the entire block (header, payload + padding,
                  footer) */
  uint32_t flags;
#ifdef CONFIG_KHEAP_TRACE
  kheap_alloc_id_t alloc_id;
#endif
  struct list_node free_node;
};

struct kheap_footer {
  size_t size; /* The size of the entire block
                  (header, payload + padding,footer) */
};

#define KHEAP_MIN_BLOCK_SIZE                                                   \
  (sizeof(struct kheap_header) + KHEAP_PADDING_ALIGN +                         \
   sizeof(struct kheap_footer))

static struct list kheap_free_list = LIST_INIT(kheap_free_list);

static vaddr_t kheap_start;
static vaddr_t kheap_end;

int32_t __init kheap_init(void) {
  paddr_t phys;

  size_t frames = 256;
  size_t block_size = PMM_FRAME_SIZE * frames;

  /* Try to allocate 1 MiB */
  KERR_TRY(PMM_ALLOC_LOWMEM(frames, &phys));

  kheap_start = PHYS_TO_VIRT(phys);
  kheap_end = kheap_start + block_size;

  /* Create the first free block */
  struct kheap_header *hdr = (struct kheap_header *)kheap_start;
  hdr->size = block_size;
  hdr->flags = 0;
  list_node_init(&hdr->free_node);

  struct kheap_footer *footer =
      (struct kheap_footer *)((uint8_t *)kheap_end -
                              sizeof(struct kheap_footer));

  footer->size = block_size;

  /* Initialize free list */
  list_init(&kheap_free_list);
  list_insert_front(&kheap_free_list, &hdr->free_node);

  return KERR_OK;
}

#ifdef CONFIG_KHEAP_TRACE_LOG

static void kheap_trace_log(const struct kheap_trace_event *event) {
  const char *operation;

  switch (event->operation) {
  case KHEAP_TRACE_ALLOC:
    operation = "ALLOC";
    break;

  case KHEAP_TRACE_FREE:
    operation = "FREE";
    break;

  default:
    operation = "UNKNOWN";
    break;
  }

  pr_debug("kheap: %s id=%u addr=%p size=%d\n", operation, event->alloc_id,
           (void *)event->address, event->size);
}

#endif

#ifdef CONFIG_KHEAP_TRACE

static void kheap_trace_record(const struct kheap_trace_event *event) {
  arch_irqflags_t flags = arch_local_irq_save();

  trace.events[trace.head] = *event;

  trace.head = (trace.head + 1) & (CONFIG_KHEAP_TRACE_EVENTS - 1);

  if (trace.count < CONFIG_KHEAP_TRACE_EVENTS)
    trace.count++;

  arch_local_irq_restore(flags);
}

static kheap_alloc_id_t kheap_trace_next_id(void) {
  arch_irqflags_t flags = arch_local_irq_save();

  kheap_alloc_id_t id = next_alloc_id++;

  if (next_alloc_id == 0)
    next_alloc_id = 1;

  arch_local_irq_restore(flags);

  return id;
}

static void kheap_trace_event_record(uintptr_t address, size_t size,
                                     enum kheap_trace_operation op,
                                     kheap_alloc_id_t alloc_id) {
  struct kheap_trace_event event = {
      .alloc_id = alloc_id,
      .address = address,
      .operation = op,
      .size = size,
      .nr_frames = 0,
  };

  struct arch_stacktrace stack;
  arch_stacktrace_init(&stack);

  uintptr_t ptr;
  arch_stacktrace_for_each(&stack, &ptr, CONFIG_KHEAP_TRACE_FRAMES) {
    event.frames[event.nr_frames++] = ptr;
  }

  kheap_trace_record(&event);
#ifdef CONFIG_KHEAP_TRACE_LOG
  kheap_trace_log(&event);
#endif
}

#endif

void *kmalloc(size_t size) {

  if (size == 0)
    return KERR_PTR(-KERR_INVAL);

  size_t payload_size = ALIGN_UP(size, KHEAP_PADDING_ALIGN);

  size_t block_size =
      sizeof(struct kheap_header) + payload_size + sizeof(struct kheap_footer);

  struct list_node *node;

  /* First-fit free list */
  list_for_each(node, &kheap_free_list) {

    struct kheap_header *hdr = (struct kheap_header *)container_of(
        node, struct kheap_header, free_node);

    if (hdr->size >= block_size) {
      /*
       * Block found
       *
       * 2 cases:
       *  - do not split if the remained space is not sufficient to allocate
       *    even the minimum-size block
       *  - split if the free block remained after the allocation still can
       *    contain another block with minimum requirements
       *    (header size + payload min + footer size)
       */

      size_t old_size = hdr->size;
      size_t remaining = old_size - block_size;

      if (remaining >= KHEAP_MIN_BLOCK_SIZE) {
        // split is possible

        // update the header
        MASK_SET(hdr->flags, KHEAP_FLAG_ALLOC);
        hdr->size = block_size;

        // create a new footer
        struct kheap_footer *footer =
            (struct kheap_footer *)((uint8_t *)hdr + block_size -
                                    sizeof(struct kheap_footer));

        footer->size = block_size;

        // the new free block starts exactly after the allocated block
        struct kheap_header *free_hdr =
            (struct kheap_header *)(struct kheap_footer *)&footer[1];

        MASK_CLEAR(free_hdr->flags, KHEAP_FLAG_ALLOC); // mark the block as free
        free_hdr->size = remaining;                    // update free block size

#ifdef CONFIG_KHEAP_TRACE
        free_hdr->alloc_id = 0;
#endif

        // create the new footer
        struct kheap_footer *free_footer =
            (struct kheap_footer *)((uint8_t *)free_hdr + remaining -
                                    sizeof(struct kheap_footer));

        free_footer->size = remaining;

        // replace the old free list header with the new one
        list_node_init(&free_hdr->free_node);
        list_replace(&hdr->free_node, &free_hdr->free_node);

      } else {
        // split is not possible

        // remove the block from the freelist
        list_remove(&hdr->free_node);

        // mark the entire block as allocated
        MASK_SET(hdr->flags, KHEAP_FLAG_ALLOC);
      }

      uintptr_t address = (uintptr_t)(struct kheap_header *)&hdr[1];

#ifdef CONFIG_KHEAP_TRACE
      hdr->alloc_id = kheap_trace_next_id();
      kheap_trace_event_record(address, block_size, KHEAP_TRACE_ALLOC,
                               hdr->alloc_id);
#endif

      // return a valid pointer
      return (void *)address;
    }
  }

  return KERR_PTR(-KERR_NOMEM);
}

/**
 * @brief Merge two adjacent free blocks
 *
 * @param left Pointer to the first header
 * @param right Pointer to the second header
 *
 * This function does not update the freelist and does not check for errors:
 *   - both blocks must be free
 *   - left must be before right in memory
 *   - left and right blocks must be adjacent
 */
static void kheap_merge(struct kheap_header *left, struct kheap_header *right) {
  left->size += right->size;

  struct kheap_footer *footer =
      (struct kheap_footer *)((uint8_t *)right + right->size -
                              sizeof(struct kheap_footer));

  footer->size = left->size;
}

void *kzalloc(size_t size) {
  void *ret = kmalloc(size);

  if (KERR_PTR_IS_ERR(ret))
    return ret;

  memset(ret, 0, size);

  return ret;
}

int32_t kfree(void *ptr) {
  if (!ptr)
    return -KERR_INVAL;

  if ((vaddr_t)ptr < kheap_start + sizeof(struct kheap_header) ||
      (vaddr_t)ptr >= (kheap_end - KHEAP_MIN_BLOCK_SIZE))
    return -KERR_INVAL;

  // the pointer should also be 4-byte aligned
  if ((vaddr_t)ptr % 4 != 0)
    return -KERR_INVAL;

  struct kheap_header *hdr =
      (struct kheap_header *)((uint8_t *)ptr - sizeof(struct kheap_header));

  // mark the block as free
  if (!MASK_TEST(hdr->flags, KHEAP_FLAG_ALLOC))
    return -KERR_INVAL;

#ifdef CONFIG_KHEAP_TRACE
  kheap_trace_event_record((uintptr_t)ptr, hdr->size, KHEAP_TRACE_FREE,
                           hdr->alloc_id);
#endif

  MASK_CLEAR(hdr->flags, KHEAP_FLAG_ALLOC);

  /**
   * Coalescing
   *
   * After freeing the current block, check whether the previous and next
   * blocks are free to make a larger and unique contiguous free block.
   */
  struct kheap_header *next_hdr = NULL;
  struct kheap_footer *prev_footer = NULL;
  struct kheap_header *prev_hdr = NULL;

  bool next_free = false;
  bool prev_free = false;

  /* Check whether the next block is free
   * If ptr points to the last heap block, do not access the next header
   * (it does not exist)
   */
  if ((vaddr_t)hdr + hdr->size < kheap_end) {
    next_hdr = (struct kheap_header *)((uint8_t *)hdr + hdr->size);

    next_free = !MASK_TEST(next_hdr->flags, KHEAP_FLAG_ALLOC);
  }

  /* Check whether the previous block is free
   * If ptr points to the first heap block, do not dereference the block
   * size stored on the footer
   */
  if ((vaddr_t)hdr != kheap_start) {
    prev_footer =
        (struct kheap_footer *)((uint8_t *)hdr - sizeof(struct kheap_footer));

    prev_hdr = (struct kheap_header *)((uint8_t *)hdr - prev_footer->size);

    prev_free = !MASK_TEST(prev_hdr->flags, KHEAP_FLAG_ALLOC);
  }

  /* Coalescing Logic
   *
   * Merge the current block with adjacent free blocks.
   *
   * If the previous block is free, merge it with the current block and use the
   * previous block as the resulting block.
   *
   * If the next block is free, remove it from the free list and merge it with
   * the resulting block
   *
   * The resulting block is inserted into the free list only if the previous
   * block was not already free
   */
  if (prev_free) {
    kheap_merge(prev_hdr, hdr);
    hdr = prev_hdr;
  }

  if (next_free) {
    list_remove(&next_hdr->free_node);
    kheap_merge(hdr, next_hdr);
  }

  if (!prev_free) {
    list_insert_front(&kheap_free_list, &hdr->free_node);
  }

  return KERR_OK;
}

void kheap_dump(void) {
  vaddr_t addr = kheap_start;

  size_t total_blocks = 0;
  size_t allocated_blocks = 0;
  size_t free_blocks = 0;
  size_t allocated_bytes = 0;
  size_t free_bytes = 0;

  pr_debug("KHEAP DUMP\n");
  pr_debug("--------------------------------\n");

  /*
   * Walk through all heap blocks.
   */
  while (addr < kheap_end) {
    struct kheap_header *hdr = (struct kheap_header *)addr;

    /*
     * Validate the block size before accessing the next block.
     */
    if (hdr->size < KHEAP_MIN_BLOCK_SIZE || hdr->size > kheap_end - addr ||
        hdr->size % KHEAP_PADDING_ALIGN != 0) {
      pr_debug("CORRUPTED BLOCK at %p size=%d\n", hdr, hdr->size);
      break;
    }

    bool allocated = MASK_TEST(hdr->flags, KHEAP_FLAG_ALLOC);

#ifdef CONFIG_KHEAP_TRACE
    pr_debug("%p   %d   %s   id=%u\n", hdr, hdr->size,
             allocated ? "ALLOC" : "FREE", allocated ? hdr->alloc_id : 0);
#else
    pr_debug("%p   %d   %s\n", hdr, hdr->size, allocated ? "ALLOC" : "FREE");
#endif

    total_blocks++;

    if (allocated) {
      allocated_blocks++;
      allocated_bytes += hdr->size;
    } else {
      free_blocks++;
      free_bytes += hdr->size;
    }

    addr += hdr->size;
  }

  if (addr != kheap_end)
    pr_warn("kheap: heap walk did not reach heap end\n");

  pr_debug("blocks:     %d\n", total_blocks);
  pr_debug("allocated:  %d (%d bytes)\n", allocated_blocks, allocated_bytes);
  pr_debug("free:       %d (%d bytes)\n", free_blocks, free_bytes);

  /*
   * Print the free list.
   */
  pr_debug("FREELIST\n");

  struct list_node *node;

  list_for_each(node, &kheap_free_list) {
    struct kheap_header *hdr =
        container_of(node, struct kheap_header, free_node);

    pr_debug("%p   %d\n", hdr, hdr->size);
  }

#ifdef CONFIG_KHEAP_TRACE

  /*
   * Take a snapshot of the trace buffer.
   *
   * Printing while holding the IRQ lock is avoided because printk
   * may take a considerable amount of time.
   */
  static struct kheap_trace_event snapshot[CONFIG_KHEAP_TRACE_EVENTS];

  arch_irqflags_t flags = arch_local_irq_save();

  size_t count = trace.count;

  if (count > CONFIG_KHEAP_TRACE_EVENTS)
    count = CONFIG_KHEAP_TRACE_EVENTS;

  size_t index = (trace.head + CONFIG_KHEAP_TRACE_EVENTS - count) &
                 (CONFIG_KHEAP_TRACE_EVENTS - 1);

  for (size_t i = 0; i < count; i++) {
    snapshot[i] = trace.events[index];
    index = (index + 1) & (CONFIG_KHEAP_TRACE_EVENTS - 1);
  }

  arch_local_irq_restore(flags);

  /*
   * Print chronological trace events.
   */
  pr_debug("TRACE\n");

  for (size_t i = 0; i < count; i++) {
    const struct kheap_trace_event *event = &snapshot[i];

    const char *operation;

    switch (event->operation) {
    case KHEAP_TRACE_ALLOC:
      operation = "ALLOC";
      break;

    case KHEAP_TRACE_FREE:
      operation = "FREE";
      break;

    default:
      operation = "UNKNOWN";
      break;
    }

    pr_debug("[%d] %s id=%u address=%p size=%d\n", i, operation,
             event->alloc_id, (void *)event->address, event->size);

    /*
     * Print captured stack frames.
     */
    size_t nr_frames = event->nr_frames;

    if (nr_frames > CONFIG_KHEAP_TRACE_FRAMES)
      nr_frames = CONFIG_KHEAP_TRACE_FRAMES;

    for (size_t j = 0; j < nr_frames; j++) {
      uintptr_t frame = event->frames[j];

      if (frame == 0) {
        pr_debug("    #%d <invalid>\n", j);
        continue;
      }

      /*
       * Return addresses point after the call instruction.
       * Subtract one to improve symbol lookup.
       */
      const struct kernel_symbol *symbol = kernel_symbol_lookup(frame - 1);

      if (symbol && symbol->symbol) {
        pr_debug("    #%d %p %s\n", j, (void *)frame, symbol->symbol);
      } else {
        pr_debug("    #%d %p <unknown>\n", j, (void *)frame);
      }
    }
  }

#endif

  pr_debug("--------------------------------\n");
}