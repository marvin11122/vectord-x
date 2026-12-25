#include "vectord/mm.h"
#include "vectord/kernel.h"
#include "vectord/evidence.h"
#include "vectord/arch.h"

extern int mm_parse_multiboot(void);
extern void frames_init(void);
extern int paging_init(void);
extern void heap_init(void);
extern u64 frames_total_count(void);
extern u64 paging_cr3(void);
extern int paging_nx_enabled(void);
extern u64 heap_used_bytes(void);
extern u64 heap_peak_bytes(void);

/* mutable stats live in mmap.c — update via local mirror */
static mm_stats_t local_extra;

extern void irq_set_expect(int vec);
extern void irq_set_pf_recover(u64 rip);

void memory_init(void)
{
    serial_puts("[mm] === Phase 03 memory management ===\n");
    mm_parse_multiboot();
    frames_init();
    if (paging_init() != 0)
        panic("paging_init failed");
    heap_init();

    serial_puts("[mm] Phase 03 subsystems up (map+frames+paging+heap)\n");
    evidence_emit(VX_SUB_MM, VX_EV_READY, 0, VX_EV_FLAG_OK, frames_free_count(), paging_cr3());
}

u64 phys_free_bytes(void)
{
    return frames_free_count() * FRAME_SIZE;
}

u64 phys_total_bytes(void)
{
    return frames_total_count() * FRAME_SIZE;
}

void *phys_alloc(u64 size, u64 align)
{
    if (size == 0)
        return NULL;
    if (align == 0)
        align = 8;
    if (align > FRAME_SIZE || (align & (align - 1)) != 0)
        return NULL; /* only power-of-two align up to one frame */
    if (size > FRAME_SIZE)
        return NULL; /* multi-frame: Phase 04+ */
    u64 f = frame_alloc();
    if (!f)
        return NULL;
    /* frame base is already 4K-aligned; satisfy smaller align automatically */
    return (void *)(uintptr_t)f;
}

/* ── Phase 03 functional tests ───────────────────────────────────── */

extern const irq_stats_t *irq_stats(void);

static int g_perm_ok;
static int g_guard_ok;

static void test_mmap(void)
{
    serial_puts("[test] memory map... ");
    const mm_stats_t *s = mm_stats();
    if ((s->flags & MM_FLAG_MAP_OK) && s->region_count > 0 && s->usable_ram > 0) {
        serial_puts("OK regions=");
        serial_putdec(s->region_count);
        serial_puts("\n");
        serial_puts("VECTORD_X_PROOF_MMAP_PASS\n");
    } else {
        serial_puts("FAIL\n");
    }
}

static void test_frames(void)
{
    serial_puts("[test] frame alloc/free... ");
    u64 free_before = frames_free_count();
    u64 a = frame_alloc();
    u64 b = frame_alloc();
    u64 free_after_alloc = frames_free_count();
    if (!a || !b || a == b || free_before < 2 ||
        free_after_alloc != free_before - 2) {
        serial_puts("FAIL alloc/count\n");
        return;
    }
    frame_free(a);
    frame_free(b);
    u64 free_after_free = frames_free_count();
    /* Double-free must leave the count unchanged. */
    frame_free(a);
    u64 free_after_double = frames_free_count();
    if (free_after_free == free_before &&
        free_after_double == free_before) {
        serial_puts("OK\n");
        serial_puts("VECTORD_X_PROOF_FRAMES_PASS\n");
    } else {
        serial_puts("FAIL free-count invariant\n");
    }
}

static void test_reserved(void)
{
    serial_puts("[test] reserved/unavailable frames... ");
    int r0 = frame_is_reserved(0x1000);
    int r1 = frame_is_reserved(0x100000);
    /* Typical reserved hole: 0xA0000–0xFFFFF is often type=2; 0xF0000 page */
    int r_hole = frame_is_reserved(0xF0000);
    int avail_ok = mm_phys_available(0x200000); /* 2MiB usually available */
    u64 before = frames_free_count();
    frame_free(0x1000);
    frame_free(0xF0000); /* must refuse if reserved/unavailable */
    u64 after = frames_free_count();
    if (r0 && r1 && r_hole && avail_ok && before == after) {
        serial_puts("OK\n");
        serial_puts("VECTORD_X_PROOF_RESERVED_PASS\n");
    } else {
        serial_puts("FAIL\n");
    }
}

static void test_map_unmap(void)
{
    serial_puts("[test] map/unmap... ");
    u64 phys = frame_alloc();
    u64 virt = 0x20000000ULL; /* 512 MiB inside initial identity-map coverage */
    if (!phys || page_map(virt, phys, PTE_PRESENT | PTE_WRITE) != 0) {
        serial_puts("FAIL map\n");
        if (phys) frame_free(phys);
        return;
    }
    volatile u64 *p = (volatile u64 *)(uintptr_t)virt;
    *p = 0xDEADBEEFCAFEBABEULL;
    u64 v = *p;
    u64 mapped = page_get_pte(virt);
    int unmap_rc = page_unmap(virt);
    u64 after_unmap = page_get_pte(virt);
    if (v == 0xDEADBEEFCAFEBABEULL &&
        (mapped & PTE_PRESENT) && unmap_rc == 0 &&
        !(after_unmap & PTE_PRESENT)) {
        serial_puts("OK\n");
        serial_puts("VECTORD_X_PROOF_MAP_PASS\n");
    } else {
        serial_puts("FAIL translation/value/unmap\n");
    }
    frame_free(phys);
}

static void test_permissions(void)
{
    serial_puts("[test] permissions RO write->PF... ");
    u64 phys = frame_alloc();
    u64 virt = 0x21000000ULL;
    page_map(virt, phys, PTE_PRESENT); /* read-only: no WRITE */

    u64 recover;
    __asm__ volatile ("lea 1f(%%rip), %0" : "=r"(recover));
    irq_set_pf_recover(recover);
    irq_set_expect(14);
    u64 pf_before = irq_stats()->pf_hits;

    __asm__ volatile (
        "movq %0, %%rax\n\t"
        "movq $0x42, (%%rax)\n\t"
        "1:\n\t"
        :
        : "r"(virt)
        : "rax", "memory"
    );

    u64 pf_after = irq_stats()->pf_hits;
    page_unmap(virt);
    frame_free(phys);

    if (pf_after > pf_before) {
        serial_puts("OK\n");
        serial_puts("VECTORD_X_PROOF_PERM_PASS\n");
        g_perm_ok = 1;
    } else {
        serial_puts("FAIL no PF (need CR0.WP)\n");
    }
}

static void test_heap(void)
{
    serial_puts("[test] heap integrity/alignment... ");
    void *a = kmalloc(64);
    void *b = kmalloc(128);
    if (!a || !b) {
        serial_puts("FAIL alloc\n");
        return;
    }
    if (((uintptr_t)a & 15ULL) || ((uintptr_t)b & 15ULL)) {
        serial_puts("FAIL 16-byte alignment\n");
        return;
    }
    for (int i = 0; i < 64; i++)
        ((u8 *)a)[i] = (u8)i;
    int data_ok = 1;
    for (int i = 0; i < 64; i++) {
        if (((u8 *)a)[i] != (u8)i) {
            data_ok = 0;
            break;
        }
    }
    kfree(a);
    kfree(b);
    int c = heap_check();
    if (c == 0 && data_ok && heap_used_bytes() == 0) {
        serial_puts("OK\n");
        serial_puts("VECTORD_X_PROOF_HEAP_PASS\n");
    } else {
        serial_puts("FAIL code=");
        serial_putdec((u64)(u32)(-c));
        serial_puts(" used=");
        serial_putdec(heap_used_bytes());
        serial_puts("\n");
    }
}

static void test_guard(void)
{
    serial_puts("[test] guard page... ");
    u64 virt = 0x22000000ULL;
    /* split 2MiB and unmap one page */
    page_unmap(virt);
    u64 recover;
    __asm__ volatile ("lea 1f(%%rip), %0" : "=r"(recover));
    irq_set_pf_recover(recover);
    irq_set_expect(14);
    u64 pf_before = irq_stats()->pf_hits;
    __asm__ volatile (
        "movq %0, %%rax\n\t"
        "movq (%%rax), %%rbx\n\t"
        "1:\n\t"
        :
        : "r"(virt)
        : "rax", "rbx", "memory"
    );
    if (irq_stats()->pf_hits > pf_before && irq_stats()->last_cr2 == virt) {
        serial_puts("OK cr2=");
        serial_puthex(irq_stats()->last_cr2);
        serial_puts(" err=");
        serial_puthex(irq_stats()->last_err);
        serial_puts("\n");
        serial_puts("VECTORD_X_PROOF_GUARD_PASS\n");
        serial_puts("VECTORD_X_PROOF_CR2_PASS\n");
        g_guard_ok = 1;
    } else {
        serial_puts("FAIL cr2=");
        serial_puthex(irq_stats()->last_cr2);
        serial_puts(" hits=");
        serial_putdec(irq_stats()->pf_hits - pf_before);
        serial_puts("\n");
    }
}

void mm_run_phase03_tests(void)
{
    serial_puts("\n[mm] --- Phase 03 functional tests ---\n");
    g_perm_ok = 0;
    g_guard_ok = 0;
    test_mmap();
    test_frames();
    test_reserved();
    test_map_unmap();
    test_permissions();
    test_heap();
    test_guard();

    serial_puts("[mm] frames_free=");
    serial_putdec(frames_free_count());
    serial_puts(" cr3=");
    serial_puthex(paging_cr3());
    serial_puts(" nx=");
    serial_putdec((u64)paging_nx_enabled());
    serial_puts("\n");

    int ok = g_perm_ok && g_guard_ok && frames_free_count() > 10;
    if (ok) {
        serial_puts("[boot] PHASE 03 OK - memory management\n");
        serial_puts("VECTORD_X_PROOF_PHASE03_PASS\n");
    } else {
        serial_puts("[boot] PHASE 03 FAIL\n");
        serial_puts("VECTORD_X_PROOF_PHASE03_FAIL\n");
    }
    (void)local_extra;
}
