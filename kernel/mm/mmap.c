#include "vectord/mm.h"
#include "vectord/multiboot2.h"
#include "vectord/kernel.h"
#include "vectord/evidence.h"

static u32 g_mb_magic;
static void *g_mb_info;
static mm_stats_t g_stats;

void mm_set_multiboot(u32 magic, void *info)
{
    g_mb_magic = magic;
    g_mb_info = info;
}

const mm_stats_t *mm_stats(void)
{
    return &g_stats;
}

mm_stats_t *mm_stats_mut(void)
{
    return &g_stats;
}

u32 mm_mb_magic(void) { return g_mb_magic; }
void *mm_mb_info(void) { return g_mb_info; }

static int add_overflow_u64(u64 a, u64 b, u64 *out)
{
    if (a > ~0ULL - b)
        return -1;
    *out = a + b;
    return 0;
}

static void add_region(u64 base, u64 len, u32 type)
{
    u64 end;
    if (len == 0 || g_stats.region_count >= MM_MAX_REGIONS)
        return;
    if (add_overflow_u64(base, len, &end) != 0)
        return; /* drop overflowing entries */
    mm_region_t *r = &g_stats.regions[g_stats.region_count++];
    r->base = base;
    r->length = len;
    r->type = type;
    if (type == MMAP_AVAILABLE)
        g_stats.usable_ram += len;
    g_stats.total_ram += len;
}

/* True if [phys, phys+PAGE) lies entirely inside some AVAILABLE region */
int mm_phys_available(u64 phys)
{
    if (phys & PAGE_MASK)
        return 0;
    u64 end = phys + FRAME_SIZE;
    for (u32 i = 0; i < g_stats.region_count; i++) {
        mm_region_t *r = &g_stats.regions[i];
        if (r->type != MMAP_AVAILABLE)
            continue;
        u64 rend;
        if (add_overflow_u64(r->base, r->length, &rend) != 0)
            continue;
        if (phys >= r->base && end <= rend)
            return 1;
    }
    return 0;
}

int mm_parse_multiboot(void)
{
    g_stats.region_count = 0;
    g_stats.total_ram = 0;
    g_stats.usable_ram = 0;
    g_stats.flags = 0;

    if (g_mb_magic != MB2_MAGIC || !g_mb_info) {
        serial_puts("[mmap] FATAL: Multiboot2 info required (fail-closed)\n");
        panic("mmap: no Multiboot2 info");
    }

    mb2_info_t *info = (mb2_info_t *)g_mb_info;
    if (info->total_size < 8 + 8) {
        serial_puts("[mmap] FATAL: total_size too small\n");
        panic("mmap: bad total_size");
    }

    /* Bound tag walk to total_size only — info block is in reserved boot mem */
    u8 *base = (u8 *)info;
    u8 *end = base + info->total_size;
    u8 *p = base + 8;
    int found_mmap = 0;

    while (p + sizeof(mb2_tag_t) <= end) {
        mb2_tag_t *tag = (mb2_tag_t *)p;
        if (tag->type == MB2_TAG_END)
            break;
        if (tag->size < sizeof(mb2_tag_t)) {
            serial_puts("[mmap] FATAL: tag size < header\n");
            panic("mmap: corrupt tag");
        }
        /* tag must lie entirely inside info block */
        if (tag->size > (u32)(end - p)) {
            serial_puts("[mmap] FATAL: tag exceeds info block\n");
            panic("mmap: tag OOB");
        }

        if (tag->type == MB2_TAG_MMAP) {
            if (tag->size < sizeof(mb2_tag_mmap_t)) {
                panic("mmap: mmap tag too small");
            }
            mb2_tag_mmap_t *mt = (mb2_tag_mmap_t *)tag;
            u32 esz = mt->entry_size;
            if (esz < sizeof(mb2_mmap_entry_t)) {
                serial_puts("[mmap] FATAL: entry_size too small\n");
                panic("mmap: bad entry_size");
            }
            u8 *ep = p + sizeof(mb2_tag_mmap_t);
            u8 *eend = p + tag->size;
            found_mmap = 1;
            while (ep + esz <= eend) {
                mb2_mmap_entry_t *e = (mb2_mmap_entry_t *)ep;
                add_region(e->addr, e->len, e->type);
                ep += esz;
            }
        }

        u32 sz = (tag->size + 7u) & ~7u;
        if (sz < tag->size || p + sz < p) {
            panic("mmap: tag align overflow");
        }
        p += sz;
    }

    if (!found_mmap || g_stats.region_count == 0 || g_stats.usable_ram == 0) {
        serial_puts("[mmap] FATAL: no usable Multiboot2 memory map\n");
        panic("mmap: empty/unusable map (fail-closed)");
    }

    g_stats.flags |= MM_FLAG_MAP_OK;
    serial_puts("[mmap] regions=");
    serial_putdec(g_stats.region_count);
    serial_puts(" usable=");
    serial_putdec(g_stats.usable_ram / (1024 * 1024));
    serial_puts(" MiB (fail-closed OK)\n");

    for (u32 i = 0; i < g_stats.region_count && i < 12; i++) {
        mm_region_t *r = &g_stats.regions[i];
        serial_puts("  [");
        serial_putdec(i);
        serial_puts("] ");
        serial_puthex(r->base);
        serial_puts("+");
        serial_puthex(r->length);
        serial_puts(" type=");
        serial_putdec(r->type);
        serial_puts("\n");
    }
    evidence_emit(VX_SUB_MM, VX_EV_INIT, 0, VX_EV_FLAG_OK, g_stats.region_count, g_stats.usable_ram);
    return 0;
}
