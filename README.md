# VECTORD X

**A cognitive bare-metal research system** — one canonical kernel line.

```text
Hardware × Mathematics × Memory × Learning
```

> **Architecture law:** *AI may compute on metal. The kernel must never depend on AI.*  
> `kernel_init — AI NOT required`

Built for **AETHERION-class** hardware (x86_64, SSE4.2, optional GPU later), developed and proven entirely in **QEMU** first.

---

## Status

| Phase | Name | Gate |
|------:|------|------|
| **01** | Boot foundation | **PASS** — Multiboot2, serial, VGA |
| **02** | Interrupt foundation | **PASS** — IDT, INT3, #UD, #PF, PIT/EOI |
| **03** | Memory management | **PASS** — mmap, frames, CR3, heap, perms, guard |
| **04** | Fusion kernel | **PASS** — sched, VECOSHM guest, clifford tick |
| 05 | IPC | planned |
| 06 | VECOSHM host↔guest | planned |
| 07–10 | Cognitive runtime | planned (Clifford host lib already present) |

Every phase has three proofs: **build · runtime · functional**.  
Host unit tests alone never count as guest integration.

---

## Quick start

### Dependencies (Debian/Ubuntu)

```bash
sudo apt install build-essential nasm qemu-system-x86 grub-pc-bin grub-common xorriso mtools
```

### Build & prove

```bash
git clone https://github.com/marvin11122/vectord-x.git
cd vectord-x

make all          # kernel ELF + ISO + host tests
make phase04      # full gate through Fusion Kernel (recommended)
make ci           # local CI + GitHub commit status (no Actions scope needed)

# individual gates
make phase01
make phase02
make phase03

# optional GUI screenshot (VNC screendump)
./scripts/qemu_gui_shot.sh
```

### Run manually

```bash
# serial console
qemu-system-x86_64 -cdrom build/vectord-x.iso -m 256M -serial mon:stdio -nographic

# with VGA
qemu-system-x86_64 -cdrom build/vectord-x.iso -m 256M -vga std -display gtk
```

Success markers on serial (excerpt):

```text
VECTORD_X_PROOF_PHASE01_PASS
VECTORD_X_PROOF_PHASE02_PASS
VECTORD_X_PROOF_PHASE03_PASS
```

---

## Layout

```text
vectord-x/
├── boot/                 Multiboot2 + long-mode entry
├── kernel/
│   ├── core/             main, serial, panic
│   ├── arch/x86_64/      GDT/IDT/ISR/PIC/PIT
│   ├── mm/               mmap, frames, paging, heap
│   ├── drivers/          VGA text
│   └── evidence/         structured telemetry
├── include/vectord/      public headers (kernel + host)
├── runtime/clifford/     Cl(3,0) reference (host-tested)
├── services/             (future: vecoshm, fusion)
├── tests/unit/           host unit tests
├── scripts/              QEMU proof gates
├── docs/                 architecture + phase notes
└── proof/                last gate result markers
```

---

## Design rules (non-negotiable)

1. **One kernel line** — no parallel VecOS/VECTORD forks in this repo.
2. **Kernel ≠ AI** — cognitive engines are optional runtime modules.
3. **QEMU before bare metal** — AETHERION only after phase gates are green.
4. **Evidence over vibes** — serial markers + scripts, not screenshots alone.
5. **Safe defaults** — no destructive host ops from guest tooling.

VECOSHM ABI v2 headers live in `include/vectord/vecoshm.h` (host↔guest contract for Phase 06).

---

## Brother / collaborator checklist

```bash
# 1) clone
git clone https://github.com/marvin11122/vectord-x.git && cd vectord-x

# 2) prove current tip
make phase03 && cat proof/phase03.result

# 3) branch for work
git checkout -b feat/your-thing

# 4) never break the law
#    - no AI required in kernel_init path
#    - add VECTORD_X_PROOF_* markers for new gates
```

See [CONTRIBUTING.md](CONTRIBUTING.md).

---

## License

MIT — see [LICENSE](LICENSE).

## Credits

Research OS line for the AETHERION lab. Phase 01–03 implemented and gated in QEMU (2026).
