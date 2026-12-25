/* Evidence Runtime Monitor — structured telemetry */
#ifndef VECTORD_EVIDENCE_H
#define VECTORD_EVIDENCE_H

#include "vectord/types.h"

/* Subsystems */
enum {
    VX_SUB_BOOT       = 1,
    VX_SUB_MM         = 2,
    VX_SUB_IRQ        = 3,
    VX_SUB_SCHED      = 4,
    VX_SUB_IPC        = 5,
    VX_SUB_VECOSHM    = 6,
    VX_SUB_CLIFFORD   = 7,
    VX_SUB_HIPPOCAMPUS= 8,
    VX_SUB_INFERENCE  = 9,
    VX_SUB_AKASHA     = 10,
    VX_SUB_DRIVER     = 11,
    VX_SUB_PANIC      = 255
};

/* Events */
enum {
    VX_EV_INIT        = 1,
    VX_EV_READY       = 2,
    VX_EV_ALLOC       = 3,
    VX_EV_FREE        = 4,
    VX_EV_IRQ         = 5,
    VX_EV_TASK_SWITCH = 6,
    VX_EV_MSG_SEND    = 7,
    VX_EV_MSG_RECV    = 8,
    VX_EV_SHM_REQ     = 9,
    VX_EV_SHM_RSP     = 10,
    VX_EV_MATH_OP     = 11,
    VX_EV_RECALL      = 12,
    VX_EV_LEARN       = 13,
    VX_EV_ERROR       = 100,
    VX_EV_PANIC       = 255
};

typedef struct VECTORD_PACKED {
    u64 timestamp;   /* ticks or host ns when available */
    u64 sequence;
    u32 subsystem;
    u32 event;
    i32 result;
    u32 flags;
    u64 state_hash;
    u64 arg0;
    u64 arg1;
} vectord_event_t;

#define VX_EV_FLAG_OK       (1u << 0)
#define VX_EV_FLAG_ERR      (1u << 1)
#define VX_EV_FLAG_HOST     (1u << 2)
#define VX_EV_FLAG_GUEST    (1u << 3)

void evidence_init(void);
void evidence_emit(u32 subsystem, u32 event, i32 result, u32 flags, u64 a0, u64 a1);
u64  evidence_sequence(void);
u64  evidence_state_hash(void);

#endif
