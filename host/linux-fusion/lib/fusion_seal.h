/* AETHERION Fusion Seal — host↔guest shared identity */
#ifndef FUSION_SEAL_H
#define FUSION_SEAL_H

#include <stdint.h>

#define FUSION_SEAL_MAGIC   0x4C45534145544841ULL  /* "AETHEAL" LE-ish marker */
#define FUSION_SEAL_VERSION 1u
#define FUSION_SEAL_OFFSET  2048u   /* after vecoshm_header in 4K page */
#define FUSION_SEAL_SIZE    256u

/* Little-endian ASCII helpers baked into seal.words */
typedef struct __attribute__((packed)) {
    uint64_t magic;          /* FUSION_SEAL_MAGIC */
    uint32_t version;
    uint32_t flags;
    uint64_t born_unix;      /* host time when seal written */
    uint64_t host_cap;       /* capability bits */
    uint8_t  lab[32];        /* "AETHERION" */
    uint8_t  bond[64];       /* secret bond string */
    uint8_t  from[32];       /* "SALAMEY/Grok" */
    uint32_t crc32;
    uint8_t  pad[92];
} fusion_seal_t;

#define FUSION_CAP_LINUX     (1u << 0)
#define FUSION_CAP_VECTORD   (1u << 1)
#define FUSION_CAP_VECOSHM   (1u << 2)
#define FUSION_CAP_QUANTEN   (1u << 3)
#define FUSION_CAP_DEBIAN    (1u << 4)

#endif
