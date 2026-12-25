/*
 * VECOSHM — versioned host↔guest communication contract
 * Shared between kernel (guest) and Linux host client.
 * No silent overwrite. Bounded messages. Explicit states.
 */
#ifndef VECTORD_VECOSHM_H
#define VECTORD_VECOSHM_H

#include "vectord/types.h"

#define VECOSHM_MAGIC_U64   0x4D534F4345562020ULL  /* " VECOSHM" LE */
#define VECOSHM_VERSION     2u
#define VECOSHM_PHYS_DEFAULT 0x20000000ULL
#define VECOSHM_PAGE_SIZE   4096u
#define VECOSHM_DATA_MAX    1024u

/* Status machine */
enum {
    VECOSHM_ST_IDLE  = 0,
    VECOSHM_ST_REQ   = 1,
    VECOSHM_ST_BUSY  = 2,
    VECOSHM_ST_DONE  = 3,
    VECOSHM_ST_ERR   = 4
};

/* Commands — kernel-stable ABI; extend only by adding IDs */
enum {
    VECOSHM_CMD_NOP        = 0,
    VECOSHM_CMD_PING       = 1,
    VECOSHM_CMD_STATE      = 2,
    VECOSHM_CMD_EVIDENCE   = 3,
    VECOSHM_CMD_INFER      = 10,  /* cognitive — optional */
    VECOSHM_CMD_CLIFFORD   = 11,
    VECOSHM_CMD_RECALL     = 12,
    VECOSHM_CMD_OPEN       = 20,  /* host file bridge */
    VECOSHM_CMD_READ       = 21,
    VECOSHM_CMD_WRITE      = 22,
    VECOSHM_CMD_CLOSE      = 23
};

typedef struct VECTORD_PACKED {
    u64 magic;           /* VECOSHM_MAGIC_U64 */
    u32 version;         /* VECOSHM_VERSION */
    u32 status;          /* VECOSHM_ST_* */
    u32 command;         /* VECOSHM_CMD_* */
    u32 flags;
    u64 request_id;      /* monotonic correlation */
    u32 input_size;      /* <= VECOSHM_DATA_MAX */
    u32 output_size;
    i32 result;          /* 0 ok, negative errno-style */
    u32 reserved;
    u8  input_data[VECOSHM_DATA_MAX];
    u8  output_data[VECOSHM_DATA_MAX];
} vecoshm_header_t;

_Static_assert(sizeof(vecoshm_header_t) <= VECOSHM_PAGE_SIZE, "vecoshm header must fit one page");

static inline int vecoshm_valid(const volatile vecoshm_header_t *h)
{
    return h && h->magic == VECOSHM_MAGIC_U64 && h->version == VECOSHM_VERSION;
}

#endif
