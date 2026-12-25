/* VECTORD X — Scheduler (Phase 04 / Fusion Kernel) */
#ifndef VECTORD_SCHED_H
#define VECTORD_SCHED_H

#include "vectord/types.h"

#define VX_TASK_MAX        16
#define VX_TASK_NAME_LEN   16
#define VX_TASK_STACK_SIZE 8192

#define VX_TASK_FREE       0
#define VX_TASK_READY      1
#define VX_TASK_RUNNING    2
#define VX_TASK_BLOCKED    3
#define VX_TASK_DEAD       4

typedef void (*vx_task_fn)(void *arg);

/* Callee-saved + rip + rsp */
typedef struct {
    u64 r15, r14, r13, r12, rbx, rbp, rip, rsp;
} vx_context_t;

typedef struct {
    u32 id;
    u32 state;
    u32 priority;
    u64 slices;
    u64 ran_ticks;
    char name[VX_TASK_NAME_LEN];
    vx_task_fn entry;
    void *arg;
    u8 *stack_base;
    u64 stack_top;
    vx_context_t ctx;
    u32 flags; /* bit0 = never started */
} vx_task_t;

#define VX_TASK_F_FRESH  1u

void scheduler_init(void);
int  task_spawn(const char *name, vx_task_fn fn, void *arg, u32 priority);
void task_yield(void);
void schedule(void);
void sched_on_tick(void);
u32  sched_current_id(void);
u64  sched_switches(void);
u64  sched_ticks(void);
const vx_task_t *sched_task(u32 id);

#endif
