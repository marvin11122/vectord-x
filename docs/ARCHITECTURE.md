# VECTORD X Architecture

## Layers

```text
COGNITIVE COMPUTING LAYER   (runtime/ — optional)
  Clifford · Hippocampus · Inference · Akasha     [planned / host refs]

SYSTEM SERVICE LAYER        (services/ — planned)
  IPC · VFS · net · VECOSHM client

VECTORD KERNEL              (kernel/)
  core · arch · mm · drivers · evidence

AETHERION HARDWARE          (QEMU first, bare metal later)
  x86_64 · PIC/PIT · RAM · (GPU later)
```

## Kernel responsibilities

1. Boot (Multiboot2 + long mode)
2. Serial + VGA diagnostics
3. Interrupts (IDT, PIC, PIT)
4. Memory (mmap, frames, paging, heap)
5. (next) Tasks, IPC, VECOSHM

## Evidence

`vectord_event_t` in `include/vectord/evidence.h` — structured ring for subsystem events.

## VECOSHM

Versioned SHM header for Linux host ↔ guest. Polling first, IRQ notify later.
