/* VECTORD X Kernel public API — AI must NOT be required for these */
#ifndef VECTORD_KERNEL_H
#define VECTORD_KERNEL_H

#include "vectord/types.h"
#include "vectord/version.h"

/* ── Task ─────────────────────────────────────────────────────────── */
#define VX_TASK_MAX           64
#define VX_TASK_STATE_FREE    0
#define VX_TASK_STATE_READY   1
#define VX_TASK_STATE_RUNNING 2
#define VX_TASK_STATE_BLOCKED 3
#define VX_TASK_STATE_DEAD    4

typedef struct {
    u64 id;
    u64 instruction_pointer;
    u64 stack_pointer;
    u32 priority;
    u32 state;
    u64 cpu_time;
} vectord_task_t;

/* ── System state ─────────────────────────────────────────────────── */
typedef struct {
    u64 total_memory;
    u64 free_memory;
    u64 active_tasks;
    u64 interrupts;
    u64 uptime_ticks;
    u32 phase;          /* build phase completed */
    u32 flags;
} vectord_system_state_t;

#define VX_SYS_FLAG_SERIAL   (1u << 0)
#define VX_SYS_FLAG_MM       (1u << 1)
#define VX_SYS_FLAG_IRQ      (1u << 2)
#define VX_SYS_FLAG_SCHED    (1u << 3)
#define VX_SYS_FLAG_IPC      (1u << 4)
#define VX_SYS_FLAG_VECOSHM  (1u << 5)

void kernel_init(void);
void memory_init(void);
void interrupt_init(void);
void scheduler_init(void);
void ipc_init(void);
void kernel_run(void) VECTORD_NORETURN;

void serial_init(void);
void serial_putc(char c);
void serial_puts(const char *s);
void serial_puthex(u64 v);
void serial_putdec(u64 v);

void panic(const char *msg) VECTORD_NORETURN;

const vectord_system_state_t *kernel_state(void);

#endif
