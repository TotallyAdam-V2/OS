

#include "heap.h"
#include "types.h"

typedef struct block {
    size_t size;
    int    free;
    struct block *next;
} block_t;

extern u8 _kernel_end[];

static block_t *heap_head;
static u64 heap_start;
static u64 heap_end;

void heap_init(void)
{
    heap_start = ((u64)(uintptr_t)_kernel_end + 15u) & ~15u;
    heap_end = heap_start + HEAP_SIZE;

    heap_head = (block_t *)heap_start;
    heap_head->size = HEAP_SIZE - sizeof(block_t);
    heap_head->free = 1;
    heap_head->next = 0;
}

void *kmalloc(size_t n)
{
    if (n == 0) n = 1;
    n = (n + 15u) & ~15u;

    for (block_t *b = heap_head; b; b = b->next) {
        if (!b->free || b->size < n)
            continue;

        if (b->size >= n + sizeof(block_t) + 16) {
            block_t *split = (block_t *)((u8 *)b + sizeof(block_t) + n);
            split->size = b->size - n - sizeof(block_t);
            split->free = 1;
            split->next = b->next;
            b->next = split;
            b->size = n;
        }
        b->free = 0;
        return (void *)((u8 *)b + sizeof(block_t));
    }
    return 0;
}

void kfree(void *ptr)
{
    if (!ptr) return;
    block_t *b = (block_t *)((u8 *)ptr - sizeof(block_t));
    b->free = 1;

    while (b->next && b->next->free) {
        block_t *victim = b->next;
        b->size += sizeof(block_t) + victim->size;
        b->next = victim->next;
    }

    block_t *prev = 0;
    for (block_t *c = heap_head; c && c != b; c = c->next)
        prev = c;
    if (prev && prev->free) {
        prev->size += sizeof(block_t) + b->size;
        prev->next = b->next;
    }
}

u64 heap_start_addr(void) { return heap_start; }
u64 heap_end_addr(void)   { return heap_end; }

static block_t *dev_heap_block;
static int dev_heap_was_free;

void dev_heap_corrupt(void)
{
    for (block_t *b = heap_head; b; b = b->next) {
        if (!b->free) continue;
        dev_heap_block = b;
        dev_heap_was_free = b->free;
        b->free = 0;
        return;
    }
}

void dev_heap_restore(void)
{
    if (!dev_heap_block) return;
    dev_heap_block->free = dev_heap_was_free;
    dev_heap_block = 0;
}
