# Contributing to VECTORD X

Welcome, brother. This repo is meant to be shared and proven together.

## Before you open a PR

1. `make phase03` must exit **0** on your machine.
2. Host tests green: `make host-tests`.
3. No secrets, no host-destructive scripts, no third kernel line.
4. New features need a **proof marker** on serial if they claim a gate:

```text
VECTORD_X_PROOF_<NAME>_PASS
```

## Architecture law

```text
kernel_init — AI NOT required
```

Cognitive code belongs under `runtime/` or future `services/`, not in the boot/IRQ/MM critical path unless it is optional and behind a flag defaulting off.

## Branching

- `main` — always green gates (01–current)
- `feat/*` — features
- `fix/*` — bugfixes
- `phaseNN-*` — phase work (preferred name for big drops)

## Commit style

```text
phase04-scheduler: context switch + proof markers

fix(mm): CR0.WP before RO permission test

docs: clarify VECOSHM polling plan
```

## Phase workflow

Each phase ships:

| Proof | Meaning |
|-------|---------|
| Build | `make kernel iso` reproducible |
| Runtime | boots under QEMU/GRUB without triple fault |
| Functional | serial markers + `scripts/qemu_phaseNN_proof.sh` |

Update `docs/PHASENN.md` and the status table in `README.md`.

## Code style

- Kernel: freestanding C11 + minimal NASM, `-mgeneral-regs-only` (no SSE in kernel)
- Headers under `include/vectord/`
- No hidden globals across modules without an API in a header

## Communication

Be direct. Prefer serial logs and proof scripts over “works on my machine”.
