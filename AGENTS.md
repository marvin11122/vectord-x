# VECTORD X — notes for AI / human agents

## Canon path

Work in this repository only. Do not revive parallel kernel trees.

## Law

```text
kernel_init — AI NOT required
```

## Prove, don't claim

```bash
make phase03
# expect PHASE03_PROOF=PASS
```

## Build flags that matter

Kernel CFLAGS include `-mgeneral-regs-only -mno-sse*` — SSE on a misaligned stack triple-faults.

## Boot path

ELF64 is **not** loaded via `qemu -kernel`. Always GRUB Multiboot2 ISO:

```bash
make iso
qemu-system-x86_64 -cdrom build/vectord-x.iso -m 256M -serial mon:stdio -nographic
```

## Phase order

01 Boot → 02 Interrupts → 03 MM → 04 Sched → 05 IPC → 06 VECOSHM → cognitive

Do not skip gates. AETHERION bare metal is after QEMU green.

## VECOSHM

ABI v2: `include/vectord/vecoshm.h`. Implementation is Phase 06.
