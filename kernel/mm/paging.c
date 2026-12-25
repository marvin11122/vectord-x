#include "vectord/mm.h"
#include "vectord/kernel.h"
#include "vectord/evidence.h"

/*
 * Take over paging from boot 2MiB identity map.
 * Strategy:
 *  1. Build NEW page tables that identity-map 0..1GiB (2MiB pages) + keep kernel live
 *  2. Load CR3 (migration test — must not triple-fault)
 *  3. Provide 4K map/unmap helpers for fine tests
 */

#define PML4_IDX(v)  (((v) >> 39) & 0x1FF)
#define PDPT_IDX(v)  (((v) >> 30) & 0x1FF)
#define PD_IDX(v)    (((v) >> 21) & 0x1FF)
#define PT_IDX(v)    (((v) >> 12) & 0x1FF)

static u64 *pml4;
static u64 kernel_cr3;
static int paging_ready;
static int nx_enabled;

static u64 *alloc_table(void)
{
    u64 p = frame_alloc();
    if (!p)
        return NULL;
    u64 *t = (u64 *)(uintptr_t)p;
    for (int i = 0; i < 512; i++)
        t[i] = 0;
    return t;
}

static int cpu_has_nx(void)
{
    u32 a, b, c, d;
    a = 0x80000000u;
    __asm__ volatile ("cpuid" : "+a"(a), "=b"(b), "=c"(c), "=d"(d));
    if (a < 0x80000001u)
        return 0;
    a = 0x80000001u;
    __asm__ volatile ("cpuid" : "+a"(a), "=b"(b), "=c"(c), "=d"(d));
    return (d & (1u << 20)) != 0;
}

static int enable_nx(void)
{
    if (!cpu_has_nx())
        return 0;

    u32 a, d;
    __asm__ volatile ("rdmsr" : "=a"(a), "=d"(d) : "c"(0xC0000080));
    /* EFER.NXE bit 11 */
    a |= (1u << 11);
    __asm__ volatile ("wrmsr" : : "c"(0xC0000080), "a"(a), "d"(d));
    nx_enabled = 1;
    return 1;
}

int paging_init(void)
{
    serial_puts("[paging] building kernel page tables...\n");
    if (enable_nx())
        serial_puts("[paging] EFER.NXE enabled (CPUID verified)\\n");
    else
        serial_puts("[paging] NX unsupported; NX mappings disabled\\n");

    /* CR0.WP: supervisor writes to RO pages fault (needed for perm tests) */
    u64 cr0;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= (1ULL << 16);
    __asm__ volatile ("mov %0, %%cr0" : : "r"(cr0) : "memory");
    serial_puts("[paging] CR0.WP enabled\n");

    pml4 = alloc_table();
    if (!pml4)
        return -1;

    /* Identity map first 1 GiB with 2 MiB pages (matches boot coverage) */
    u64 *pdpt = alloc_table();
    if (!pdpt)
        return -1;
    pml4[0] = ((u64)(uintptr_t)pdpt) | PTE_PRESENT | PTE_WRITE;

    u64 *pd = alloc_table();
    if (!pd)
        return -1;
    pdpt[0] = ((u64)(uintptr_t)pd) | PTE_PRESENT | PTE_WRITE;

    for (u32 i = 0; i < 512; i++) {
        u64 phys = (u64)i * 0x200000ULL;
        pd[i] = phys | PTE_PRESENT | PTE_WRITE | PTE_PSE;
    }

    /* CR3 migration — critical test */
    u64 new_cr3 = (u64)(uintptr_t)pml4;
    serial_puts("[paging] CR3 migration ");
    serial_puthex(new_cr3);
    serial_puts(" ... ");
    __asm__ volatile ("mov %0, %%cr3" : : "r"(new_cr3) : "memory");
    kernel_cr3 = new_cr3;
    paging_ready = 1;
    serial_puts("OK\n");

    /* Verify we can still print (kernel still mapped) */
    serial_puts("[paging] post-CR3 serial OK (kernel still mapped)\n");
    evidence_emit(VX_SUB_MM, VX_EV_READY, 0, VX_EV_FLAG_OK, new_cr3, nx_enabled);
    return 0;
}

static u64 *walk_create(u64 virt, int create)
{
    if (!paging_ready || !pml4)
        return NULL;

    u64 *t = pml4;
    u64 idx;

    idx = PML4_IDX(virt);
    if (!(t[idx] & PTE_PRESENT)) {
        if (!create)
            return NULL;
        u64 *n = alloc_table();
        if (!n)
            return NULL;
        t[idx] = ((u64)(uintptr_t)n) | PTE_PRESENT | PTE_WRITE;
    }
    t = (u64 *)(uintptr_t)(t[idx] & ~0xFFFULL);

    idx = PDPT_IDX(virt);
    if (!(t[idx] & PTE_PRESENT)) {
        if (!create)
            return NULL;
        u64 *n = alloc_table();
        if (!n)
            return NULL;
        t[idx] = ((u64)(uintptr_t)n) | PTE_PRESENT | PTE_WRITE;
    }
    /* if large page at PDPT — not used */
    t = (u64 *)(uintptr_t)(t[idx] & ~0xFFFULL);

    idx = PD_IDX(virt);
    if (t[idx] & PTE_PSE) {
        /* Split 2MiB page into 4K PT for fine control */
        if (!create)
            return NULL;
        u64 big = t[idx] & ~0xFFFULL & ~PTE_PSE;
        /* keep flags without PSE */
        u64 *pt = alloc_table();
        if (!pt)
            return NULL;
        for (u32 i = 0; i < 512; i++)
            pt[i] = (big + (u64)i * PAGE_SIZE) | PTE_PRESENT | PTE_WRITE;
        t[idx] = ((u64)(uintptr_t)pt) | PTE_PRESENT | PTE_WRITE;
    } else if (!(t[idx] & PTE_PRESENT)) {
        if (!create)
            return NULL;
        u64 *n = alloc_table();
        if (!n)
            return NULL;
        t[idx] = ((u64)(uintptr_t)n) | PTE_PRESENT | PTE_WRITE;
    }
    t = (u64 *)(uintptr_t)(t[idx] & ~0xFFFULL);
    return &t[PT_IDX(virt)];
}

int page_map(u64 virt, u64 phys, u64 flags)
{
    u64 *pte = walk_create(virt, 1);
    if (!pte)
        return -1;
    if (!nx_enabled)
        flags &= ~PTE_NX;
    *pte = (phys & ~PAGE_MASK) | (flags & (PTE_PRESENT | PTE_WRITE | PTE_USER | PTE_NX | PTE_PWT | PTE_PCD));
    if (!(flags & PTE_PRESENT))
        *pte |= PTE_PRESENT;
    __asm__ volatile ("invlpg (%0)" : : "r"(virt) : "memory");
    return 0;
}

int page_unmap(u64 virt)
{
    /* create=1 forces 2MiB→4K split so we can clear a single page */
    u64 *pte = walk_create(virt, 1);
    if (!pte)
        return -1;
    if (!(*pte & PTE_PRESENT)) {
        __asm__ volatile ("invlpg (%0)" : : "r"(virt) : "memory");
        return 0;
    }
    *pte = 0;
    __asm__ volatile ("invlpg (%0)" : : "r"(virt) : "memory");
    return 0;
}

u64 page_get_pte(u64 virt)
{
    u64 *pte = walk_create(virt, 0);
    if (!pte)
        return 0;
    return *pte;
}

void paging_reload(void)
{
    u64 c;
    __asm__ volatile ("mov %%cr3, %0" : "=r"(c));
    __asm__ volatile ("mov %0, %%cr3" : : "r"(c) : "memory");
}

u64 paging_cr3(void)
{
    return kernel_cr3;
}

int paging_nx_enabled(void)
{
    return nx_enabled;
}
