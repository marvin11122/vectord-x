#include "vectord/evidence.h"
#include "vectord/kernel.h"

#define EV_RING 256

static vectord_event_t ring[EV_RING];
static u64 seq;
static u32 head;
static u64 ticks;
static int ready;

void evidence_init(void)
{
    for (u32 i = 0; i < EV_RING; i++) {
        ring[i].sequence = 0;
        ring[i].event = 0;
    }
    seq = 0;
    head = 0;
    ticks = 0;
    ready = 1;
    evidence_emit(VX_SUB_BOOT, VX_EV_INIT, 0, VX_EV_FLAG_OK | VX_EV_FLAG_GUEST, 0, 0);
}

u64 evidence_sequence(void)
{
    return seq;
}

u64 evidence_state_hash(void)
{
    /* FNV-1a over last event fields — deterministic, cheap */
    u64 h = 14695981039346656037ULL;
    if (!ready || seq == 0)
        return h;
    const vectord_event_t *e = &ring[(head + EV_RING - 1) % EV_RING];
    const u8 *p = (const u8 *)e;
    for (u32 i = 0; i < sizeof(*e); i++) {
        h ^= p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

void evidence_emit(u32 subsystem, u32 event, i32 result, u32 flags, u64 a0, u64 a1)
{
    if (!ready)
        return;
    ticks++;
    vectord_event_t *e = &ring[head];
    head = (head + 1) % EV_RING;
    e->timestamp = ticks;
    e->sequence = ++seq;
    e->subsystem = subsystem;
    e->event = event;
    e->result = result;
    e->flags = flags;
    e->arg0 = a0;
    e->arg1 = a1;
    e->state_hash = 0;
    e->state_hash = evidence_state_hash();
}
