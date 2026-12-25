#include "vectord/mm.h"
#include "vectord/kernel.h"
#include "vectord/evidence.h"

#define HEAP_MAGIC   0x48454158u
#define HEAP_ALIGN   16ULL
#define HEAP_PAGES   64
#define HEAP_VIRT    0x10000000ULL  /* 256 MiB VA — identity also covers it */

typedef struct __attribute__((aligned(16))) heap_block {
    u32 magic;
    u32 used;
    u64 size;
    struct heap_block *next;
} heap_block_t;

/* The aligned type is padded to 32 bytes, keeping (block + 1) 16-byte aligned. */
_Static_assert(sizeof(heap_block_t) % HEAP_ALIGN == 0, "heap header alignment");

static heap_block_t *heap_head;
static u64 heap_used;
static u64 heap_peak;
static int heap_ready;

void heap_init(void)
{
    /* Map HEAP_PAGES frames to contiguous VA */
    for (int i = 0; i < HEAP_PAGES; i++) {
        u64 f = frame_alloc();
        if (!f) {
            serial_puts("[heap] FAIL frame\n");
            return;
        }
        if (page_map(HEAP_VIRT + (u64)i * PAGE_SIZE, f, PTE_PRESENT | PTE_WRITE) != 0) {
            serial_puts("[heap] FAIL map\n");
            return;
        }
    }

    u64 total = HEAP_PAGES * PAGE_SIZE;
    heap_block_t *b = (heap_block_t *)(uintptr_t)HEAP_VIRT;
    b->magic = HEAP_MAGIC;
    b->used = 0;
    b->size = total - sizeof(heap_block_t);
    b->next = NULL;
    heap_head = b;
    heap_used = 0;
    heap_peak = 0;
    heap_ready = 1;

    serial_puts("[heap] VA=");
    serial_puthex(HEAP_VIRT);
    serial_puts(" pages=");
    serial_putdec(HEAP_PAGES);
    serial_puts("\n");
}

static u64 align_up(u64 v, u64 a)
{
    if (a == 0 || v > (~0ULL - (a - 1)))
        return 0;
    return (v + a - 1) & ~(a - 1);
}

void *kmalloc(u64 size)
{
    if (!heap_ready || size == 0)
        return NULL;
    size = align_up(size, HEAP_ALIGN);
    if (size == 0)
        return NULL;

    for (heap_block_t *b = heap_head; b; b = b->next) {
        if (b->magic != HEAP_MAGIC)
            return NULL;
        if (b->used || b->size < size)
            continue;
        if (b->size >= size + sizeof(heap_block_t) + HEAP_ALIGN &&
            size <= b->size - sizeof(heap_block_t) - HEAP_ALIGN) {
            u64 need = size + sizeof(heap_block_t);
            if (need < size)
                continue; /* overflow */
            heap_block_t *n = (heap_block_t *)((u8 *)b + sizeof(heap_block_t) + size);
            n->magic = HEAP_MAGIC;
            n->used = 0;
            n->size = b->size - size - sizeof(heap_block_t);
            n->next = b->next;
            b->next = n;
            b->size = size;
        }
        b->used = 1;
        heap_used += b->size;
        if (heap_used > heap_peak)
            heap_peak = heap_used;
        return (void *)(b + 1);
    }
    return NULL;
}

void kfree(void *ptr)
{
    if (!ptr || !heap_ready)
        return;
    heap_block_t *b = ((heap_block_t *)ptr) - 1;
    if (b->magic != HEAP_MAGIC || !b->used)
        return;
    b->used = 0;
    if (heap_used >= b->size)
        heap_used -= b->size;
    else
        heap_used = 0;

    while (b->next && !b->next->used && b->next->magic == HEAP_MAGIC) {
        heap_block_t *n = b->next;
        b->size += sizeof(heap_block_t) + n->size;
        b->next = n->next;
        n->magic = 0;
    }
}

int heap_check(void)
{
    if (!heap_ready)
        return -1;
    u64 seen = 0;
    for (heap_block_t *b = heap_head; b; b = b->next) {
        if (b->magic != HEAP_MAGIC)
            return -2;
        if (b->used)
            seen += b->size;
    }
    if (seen != heap_used)
        return -4;
    return 0;
}

u64 heap_used_bytes(void) { return heap_used; }
u64 heap_peak_bytes(void) { return heap_peak; }
