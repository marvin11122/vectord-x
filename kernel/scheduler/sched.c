#include "vectord/sched.h"
#include "vectord/kernel.h"
#include "vectord/mm.h"
#include "vectord/evidence.h"
#include "vectord/arch.h"

extern void context_switch(vx_context_t *old, vx_context_t *new);

static vx_task_t tasks[VX_TASK_MAX];
static u32 current;
static u64 switches;
static u64 ticks;
static u32 need_resched;
static int sched_ready;
static u8 idle_stack[VX_TASK_STACK_SIZE] __attribute__((aligned(16)));

static void idle_task(void *arg)
{
    (void)arg;
    for (;;) {
        __asm__ volatile ("hlt");
        if (need_resched)
            task_yield();
    }
}

/* Trampoline: first entry of a fresh task */
static void task_trampoline(void)
{
    vx_task_t *t = &tasks[current];
    t->flags &= ~VX_TASK_F_FRESH;
    t->entry(t->arg);
    t->state = VX_TASK_DEAD;
    task_yield();
    for (;;)
        __asm__ volatile ("hlt");
}

void scheduler_init(void)
{
    for (u32 i = 0; i < VX_TASK_MAX; i++) {
        tasks[i].state = VX_TASK_FREE;
        tasks[i].id = i;
    }
    switches = 0;
    ticks = 0;
    need_resched = 0;
    current = 0;

    /* task 0 = idle, already "running" on current stack conceptually;
       we create idle as real task and never return to bootstrap stack for sched. */
    tasks[0].state = VX_TASK_RUNNING;
    tasks[0].priority = 0;
    tasks[0].entry = idle_task;
    tasks[0].arg = NULL;
    tasks[0].stack_base = idle_stack;
    tasks[0].stack_top = (u64)(uintptr_t)(idle_stack + VX_TASK_STACK_SIZE);
    tasks[0].flags = 0;
    for (int i = 0; i < VX_TASK_NAME_LEN - 1 && "idle"[i]; i++)
        tasks[0].name[i] = "idle"[i];
    tasks[0].name[4] = 0;

    /* capture current context placeholder */
    tasks[0].ctx.rsp = 0;
    tasks[0].ctx.rip = 0;

    sched_ready = 1;
    serial_puts("[sched] fusion scheduler ready (idle + spawn)\n");
    evidence_emit(VX_SUB_SCHED, VX_EV_INIT, 0, VX_EV_FLAG_OK, VX_TASK_MAX, 0);
}

int task_spawn(const char *name, vx_task_fn fn, void *arg, u32 priority)
{
    if (!sched_ready || !fn)
        return -1;
    for (u32 i = 1; i < VX_TASK_MAX; i++) {
        if (tasks[i].state != VX_TASK_FREE)
            continue;
        vx_task_t *t = &tasks[i];
        t->state = VX_TASK_READY;
        t->priority = priority ? priority : 1;
        t->entry = fn;
        t->arg = arg;
        t->slices = 0;
        t->ran_ticks = 0;
        t->flags = VX_TASK_F_FRESH;
        t->stack_base = (u8 *)kmalloc(VX_TASK_STACK_SIZE);
        if (!t->stack_base) {
            /* fallback static stacks */
            static u8 fallback[VX_TASK_MAX][VX_TASK_STACK_SIZE] __attribute__((aligned(16)));
            t->stack_base = fallback[i];
        }
        t->stack_top = (u64)(uintptr_t)(t->stack_base + VX_TASK_STACK_SIZE);
        /* align stack top */
        t->stack_top &= ~0xFULL;

        for (int n = 0; n < VX_TASK_NAME_LEN - 1; n++) {
            t->name[n] = name && name[n] ? name[n] : 0;
            if (!t->name[n])
                break;
        }
        t->name[VX_TASK_NAME_LEN - 1] = 0;

        /* initial context: empty callee-saved, rip=trampoline, rsp=stack_top */
        t->ctx.r15 = t->ctx.r14 = t->ctx.r13 = t->ctx.r12 = 0;
        t->ctx.rbx = t->ctx.rbp = 0;
        t->ctx.rip = (u64)(uintptr_t)task_trampoline;
        t->ctx.rsp = t->stack_top;

        serial_puts("[sched] spawn ");
        serial_puts(t->name);
        serial_puts(" id=");
        serial_putdec(i);
        serial_puts("\n");
        return (int)i;
    }
    return -1;
}

static u32 pick_next(void)
{
    /* round-robin READY with priority bias */
    u32 start = current;
    u32 best = 0;
    u32 best_prio = 0;
    int found = 0;
    for (u32 n = 1; n <= VX_TASK_MAX; n++) {
        u32 i = (start + n) % VX_TASK_MAX;
        if (tasks[i].state == VX_TASK_READY ||
            (i != current && tasks[i].state == VX_TASK_RUNNING)) {
            if (!found || tasks[i].priority >= best_prio) {
                best = i;
                best_prio = tasks[i].priority;
                found = 1;
                if (tasks[i].priority > 0 && i != 0)
                    break; /* take first non-idle preferred */
            }
        }
    }
    if (!found)
        return 0; /* idle */
    /* prefer non-idle if any READY */
    for (u32 i = 1; i < VX_TASK_MAX; i++) {
        if (tasks[i].state == VX_TASK_READY)
            return i;
    }
    return best;
}

void schedule(void)
{
    if (!sched_ready)
        return;
    need_resched = 0;
    u32 next = pick_next();
    if (next == current)
        return;

    vx_task_t *old = &tasks[current];
    vx_task_t *nw = &tasks[next];

    if (old->state == VX_TASK_RUNNING)
        old->state = VX_TASK_READY;
    nw->state = VX_TASK_RUNNING;
    current = next;
    switches++;
    nw->slices++;

    evidence_emit(VX_SUB_SCHED, VX_EV_TASK_SWITCH, 0, VX_EV_FLAG_OK, old->id, nw->id);
    context_switch(&old->ctx, &nw->ctx);
}

void task_yield(void)
{
    schedule();
}

void sched_on_tick(void)
{
    ticks++;
    if (!sched_ready)
        return;
    tasks[current].ran_ticks++;
    /* preemption quantum: every 10 ticks (~100ms at 100Hz) */
    if ((ticks % 10) == 0)
        need_resched = 1;
}

u32 sched_current_id(void) { return current; }
u64 sched_switches(void) { return switches; }
u64 sched_ticks(void) { return ticks; }

const vx_task_t *sched_task(u32 id)
{
    if (id >= VX_TASK_MAX)
        return NULL;
    return &tasks[id];
}

/* Wire PIT path: call from IRQ0 handler */
void sched_irq_hook(void)
{
    sched_on_tick();
}
