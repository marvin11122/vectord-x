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

static void add_region(u64 base, u64 len, u32 type)
{
    if (g_stats.region_count >= MM_MAX_REGIONS || len == 0)
        return;
    mm_region_t *r = &g_stats.regions[g_stats.region_count++];
    r->base = base;
    r->length = len;
    r->type = type;
    if (type == MMAP_AVAILABLE) {
        g_stats.usable_ram += len;
        g_stats.total_ram += len;
    } else {
        g_stats.total_ram += len;
    }
}

int mm_parse_multiboot(void)
{
    g_stats.region_count = 0;
    g_stats.total_ram = 0;
    g_stats.usable_ram = 0;

    if (g_mb_magic != MB2_MAGIC || !g_mb_info) {
        serial_puts("[mmap] no Multiboot2 info — synthetic 0-128MiB available\n");
        add_region(0, 128ULL * 1024 * 1024, MMAP_AVAILABLE);
        g_stats.flags |= MM_FLAG_MAP_OK;
        return 0;
    }

    mb2_info_t *info = (mb2_info_t *)g_mb_info;
    u8 *p = (u8 *)info + 8;
    u8 *end = (u8 *)info + info->total_size;
    int found_mmap = 0;

    while (p + sizeof(mb2_tag_t) <= end) {
        mb2_tag_t *tag = (mb2_tag_t *)p;
        if (tag->type == MB2_TAG_END)
            break;
        if (tag->size < 8)
            break;

        if (tag->type == MB2_TAG_MMAP) {
            mb2_tag_mmap_t *mt = (mb2_tag_mmap_t *)tag;
            u8 *ep = p + sizeof(mb2_tag_mmap_t);
            u8 *eend = p + tag->size;
            u32 esz = mt->entry_size ? mt->entry_size : 24;
            found_mmap = 1;
            while (ep + 24 <= eend) {
                mb2_mmap_entry_t *e = (mb2_mmap_entry_t *)ep;
                add_region(e->addr, e->len, e->type);
                ep += esz;
            }
        }
        /* tags are 8-byte aligned */
        u32 sz = (tag->size + 7u) & ~7u;
        p += sz;
    }

    if (!found_mmap || g_stats.region_count == 0) {
        serial_puts("[mmap] empty map — synthetic fallback\n");
        add_region(0, 128ULL * 1024 * 1024, MMAP_AVAILABLE);
    }

    g_stats.flags |= MM_FLAG_MAP_OK;
    serial_puts("[mmap] regions=");
    serial_putdec(g_stats.region_count);
    serial_puts(" usable=");
    serial_putdec(g_stats.usable_ram / (1024 * 1024));
    serial_puts(" MiB\n");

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

u32 mm_mb_magic(void) { return g_mb_magic; }
void *mm_mb_info(void) { return g_mb_info; }
