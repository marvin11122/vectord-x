# Phase 04 — Fusion Kernel

**Status: target PASS**

## What “Fusion Kernel” means here

One canonical VECTORD X line that **schedules work**, runs a **fusion tick**
(Clifford step + evidence), and owns a **VECOSHM guest synapse** (loopback in QEMU,
real host window later / IVSHMEM).

```text
AI NOT required for kernel_init
Fusion is an optional runtime layer after MM + IRQ + sched
```

## Components

| Module | Path | Role |
|--------|------|------|
| Scheduler | `kernel/scheduler/` | tasks, yield, PIT quantum |
| VECOSHM guest | `kernel/services/vecoshm/` | PING/PONG loopback ABI v2 |
| Fusion core | `kernel/fusion/` | tick = clifford + shm + stats |

## Proof markers

```text
VECTORD_X_PROOF_SCHED_SPAWN_PASS
VECTORD_X_PROOF_SCHED_CTX_PASS
VECTORD_X_PROOF_SCHED_TICK_PASS
VECTORD_X_PROOF_VECOSHM_PING_PASS
VECTORD_X_PROOF_FUSION_CLIFFORD_PASS
VECTORD_X_PROOF_FUSION_TICK_PASS
VECTORD_X_PROOF_PHASE04_PASS
FUSION KERNEL ONLINE
```

```bash
make phase04
```
