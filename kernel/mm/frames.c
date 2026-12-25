#include "vectord/mm.h"
#include "vectord/kernel.h"
#include "vectord/evidence.h"

/* Manage up to 256 MiB of RAM in 4K frames */
#define MAX_PHYS_MB     256ULL
#define MAX_FRAMES      ((MAX_PHYS_MB * 1024 * 1024) / FRAME_SIZE)
#define BITMAP_WORDS    ((MAX_FRAMES + 63) / 64)

/* Kernel + boot reserved: first 2 MiB always reserved */
#define RESERVE_END     (2ULL * 1024 * 1024)

extern const mm_stats_t *mm_stats(void);

static u64 bitmap[BITMAP_WORDS];
static u64 frames_total;
static u64 frames_free;
static u64 frames_used;
static u64 frames_reserved;
static int frames_ready;
static u64 search_hint;

static void bit_set(u64 i)
{
    bitmap[i >> 6] |= (1ULL << (i & 63));
}
static void bit_clear(u64 i)
{
    bitmap[i >> 6] &= ~(1ULL << (i & 63));
}
static int bit_test(u64 i)
{
    return (bitmap[i >> 6] >> (i & 63)) & 1;
}

static void reserve_range(u64 start, u64 end)
{
    start &= ~PAGE_MASK;
    end = (end + PAGE_MASK) & ~PAGE_MASK;
    for (u64 a = start; a < end && (a / FRAME_SIZE) < frames_total; a += FRAME_SIZE) {
        u64 i = a / FRAME_SIZE;
        if (!bit_test(i)) {
            bit_set(i);
            if (frames_free)
                frames_free--;
            frames_used++;
            frames_reserved++;
        }
    }
}

void frames_init(void)
{
    const mm_stats_t *st = mm_stats();
    u64 max_addr = 0;

    for (u32 i = 0; i < st->region_count; i++) {
        if (st->regions[i].type != MMAP_AVAILABLE)
            continue;
        u64 end = st->regions[i].base + st->regions[i].length;
        if (end > max_addr)
            max_addr = end;
    }
    if (max_addr > MAX_PHYS_MB * 1024 * 1024)
        max_addr = MAX_PHYS_MB * 1024 * 1024;
    if (max_addr < 16ULL * 1024 * 1024)
        max_addr = 128ULL * 1024 * 1024;

    frames_total = max_addr / FRAME_SIZE;
    if (frames_total > MAX_FRAMES)
        frames_total = MAX_FRAMES;

    for (u64 i = 0; i < BITMAP_WORDS; i++)
        bitmap[i] = ~0ULL; /* start all used, free available regions */

    frames_free = 0;
    frames_used = frames_total;
    frames_reserved = 0;

    /* Mark available regions free */
    for (u32 r = 0; r < st->region_count; r++) {
        if (st->regions[r].type != MMAP_AVAILABLE)
            continue;
        u64 b = st->regions[r].base;
        u64 e = b + st->regions[r].length;
        if (e > frames_total * FRAME_SIZE)
            e = frames_total * FRAME_SIZE;
        b = (b + PAGE_MASK) & ~PAGE_MASK;
        for (u64 a = b; a + FRAME_SIZE <= e; a += FRAME_SIZE) {
            u64 i = a / FRAME_SIZE;
            if (i >= frames_total)
                break;
            if (bit_test(i)) {
                bit_clear(i);
                frames_free++;
                frames_used--;
            }
        }
    }

    /* Always reserve low 2MiB (IVT, boot, early kernel, stacks) */
    reserve_range(0, RESERVE_END);

    /* Reserve kernel image rough range 1MiB- next 1MiB of code/data/bss */
    extern char __bss_end;
    u64 kend = ((u64)(uintptr_t)&__bss_end + PAGE_MASK) & ~PAGE_MASK;
    if (kend < RESERVE_END)
        kend = RESERVE_END;
    reserve_range(0x100000, kend + 0x10000);

    frames_ready = 1;
    search_hint = RESERVE_END / FRAME_SIZE;

    serial_puts("[frames] total=");
    serial_putdec(frames_total);
    serial_puts(" free=");
    serial_putdec(frames_free);
    serial_puts(" reserved=");
    serial_putdec(frames_reserved);
    serial_puts("\n");
}

u64 frame_alloc(void)
{
    if (!frames_ready || frames_free == 0)
        return 0;
    for (u64 n = 0; n < frames_total; n++) {
        u64 i = (search_hint + n) % frames_total;
        if (!bit_test(i)) {
            bit_set(i);
            frames_free--;
            frames_used++;
            search_hint = i + 1;
            u64 phys = i * FRAME_SIZE;
            evidence_emit(VX_SUB_MM, VX_EV_ALLOC, 0, VX_EV_FLAG_OK, phys, FRAME_SIZE);
            return phys;
        }
    }
    return 0;
}

void frame_free(u64 phys)
{
    if (!frames_ready || (phys & PAGE_MASK))
        return;
    u64 i = phys / FRAME_SIZE;
    if (i >= frames_total)
        return;
    if (frame_is_reserved(phys)) {
        serial_puts("[frames] REFUSE free reserved ");
        serial_puthex(phys);
        serial_puts("\n");
        return;
    }
    if (!bit_test(i)) {
        serial_puts("[frames] double-free ");
        serial_puthex(phys);
        serial_puts("\n");
        return;
    }
    bit_clear(i);
    frames_free++;
    frames_used--;
    evidence_emit(VX_SUB_MM, VX_EV_FREE, 0, VX_EV_FLAG_OK, phys, FRAME_SIZE);
}

int frame_is_reserved(u64 phys)
{
    if (phys < RESERVE_END)
        return 1;
    extern char __bss_end;
    u64 kend = ((u64)(uintptr_t)&__bss_end + PAGE_MASK) & ~PAGE_MASK;
    if (phys >= 0x100000 && phys < kend + 0x10000)
        return 1;
    return 0;
}

u64 frames_free_count(void)
{
    return frames_free;
}

u64 frames_total_count(void)
{
    return frames_total;
}
