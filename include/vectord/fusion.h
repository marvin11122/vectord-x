/* VECTORD X — Fusion Kernel core (cognitive tick + VECOSHM synapse) */
#ifndef VECTORD_FUSION_H
#define VECTORD_FUSION_H

#include "vectord/types.h"

#define FUSION_FLAG_READY      (1u << 0)
#define FUSION_FLAG_VECOSHM    (1u << 1)
#define FUSION_FLAG_SCHED      (1u << 2)
#define FUSION_FLAG_CLIFFORD   (1u << 3)

typedef struct {
    u64 ticks;
    u64 fusion_cycles;
    u64 shm_pings;
    u64 shm_pongs;
    u64 clifford_ops;
    u32 flags;
    u32 last_error;
} fusion_stats_t;

void fusion_init(void);
void fusion_tick(void);           /* one fusion quantum */
void fusion_task_main(void *arg); /* scheduler entry */
const fusion_stats_t *fusion_stats(void);
void fusion_run_phase04_tests(void);

#endif
