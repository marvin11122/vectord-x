/* VECTORD X — Memory Management API (Phase 03) */
#ifndef VECTORD_MM_H
#define VECTORD_MM_H

#include "vectord/types.h"

#define PAGE_SIZE       4096ULL
#define PAGE_MASK       (PAGE_SIZE - 1)
#define PAGE_SHIFT      12
#define FRAME_SIZE      PAGE_SIZE

/* PTE flags */
#define PTE_PRESENT     (1ULL << 0)
#define PTE_WRITE       (1ULL << 1)
#define PTE_USER        (1ULL << 2)
#define PTE_PWT         (1ULL << 3)
#define PTE_PCD         (1ULL << 4)
#define PTE_ACCESSED    (1ULL << 5)
#define PTE_DIRTY       (1ULL << 6)
#define PTE_PSE         (1ULL << 7)   /* 2MiB page */
#define PTE_GLOBAL      (1ULL << 8)
#define PTE_NX          (1ULL << 63)

/* mmap types (Multiboot) */
#define MMAP_AVAILABLE  1
#define MMAP_RESERVED   2
#define MMAP_ACPI       3
#define MMAP_NVS        4
#define MMAP_BAD        5

#define MM_MAX_REGIONS  64

typedef struct {
    u64 base;
    u64 length;
    u32 type;
} mm_region_t;

typedef struct {
    u32 region_count;
    mm_region_t regions[MM_MAX_REGIONS];
    u64 total_ram;
    u64 usable_ram;
    u64 frames_total;
    u64 frames_free;
    u64 frames_used;
    u64 frames_reserved;
    u64 heap_used;
    u64 heap_peak;
    u64 cr3;
    u32 flags;
} mm_stats_t;

#define MM_FLAG_MAP_OK      (1u << 0)
#define MM_FLAG_FRAMES_OK   (1u << 1)
#define MM_FLAG_PAGING_OK   (1u << 2)
#define MM_FLAG_HEAP_OK     (1u << 3)
#define MM_FLAG_NX_OK       (1u << 4)

/* Boot */
void mm_set_multiboot(u32 magic, void *info);
void memory_init(void);           /* full Phase-03 init */
void mm_run_phase03_tests(void);

/* Frame allocator — returns physical address or 0 */
u64  frame_alloc(void);
void frame_free(u64 phys);
int  frame_is_reserved(u64 phys);
u64  frames_free_count(void);

/* Paging */
int  page_map(u64 virt, u64 phys, u64 flags);
int  page_unmap(u64 virt);
u64  page_get_pte(u64 virt);      /* 0 if not present */
void paging_reload(void);         /* invlpg / tlb */

/* Heap */
void *kmalloc(u64 size);
void  kfree(void *ptr);
int   heap_check(void);           /* integrity; 0=ok */

/* Stats */
const mm_stats_t *mm_stats(void);
int  mm_phys_available(u64 phys); /* 1 if entirely inside AVAILABLE mmap */
u64 phys_free_bytes(void);
u64 phys_total_bytes(void);
void *phys_alloc(u64 size, u64 align); /* frame-backed; align honored within policy */

#endif
