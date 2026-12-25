#ifndef VECTORD_MULTIBOOT2_H
#define VECTORD_MULTIBOOT2_H

#include "vectord/types.h"

#define MB2_MAGIC           0x36d76289u
#define MB2_TAG_END         0
#define MB2_TAG_CMDLINE     1
#define MB2_TAG_MMAP        6
#define MB2_TAG_BASIC_MEM   4
#define MB2_TAG_FB          8

typedef struct VECTORD_PACKED {
    u32 total_size;
    u32 reserved;
} mb2_info_t;

typedef struct VECTORD_PACKED {
    u32 type;
    u32 size;
} mb2_tag_t;

typedef struct VECTORD_PACKED {
    u32 type;
    u32 size;
    u32 entry_size;
    u32 entry_version;
    /* entries follow */
} mb2_tag_mmap_t;

typedef struct VECTORD_PACKED {
    u64 addr;
    u64 len;
    u32 type;
    u32 zero;
} mb2_mmap_entry_t;

#endif
