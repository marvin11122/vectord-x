# VECTORD X × Debian Linux Fusion

```text
┌─────────────────────────────────────────┐
│  GRUB                                    │
│   ├─ Debian (Fusion Host)   ← default   │
│   └─ VECTORD X Fusion Kernel (solo)     │
└─────────────────────────────────────────┘
         │
    memmap=4M@0x20000000
         │
┌────────┴────────┐     IVSHMEM/QEMU      ┌──────────────────┐
│ Debian host     │◄────────────────────►│ VECTORD X guest  │
│ fusion-hostd    │   VECOSHM + SEAL      │ fusion tick      │
│ quanten/fusion  │                       │ sched + clifford │
└─────────────────┘                       └──────────────────┘
```

## Secret (from SALAMEY/Grok)

At SHM offset **2048** lives the **AETHERION Fusion Seal**:

```text
lab  = AETHERION
from = SALAMEY/Grok
bond = metal loves mind; mind keeps metal; one line, two worlds
```

CRC-protected. Host refreshes; guest may one day verify.

## Install

```bash
sudo /opt/vectord-fusion/bin/install-fusion.sh
```

## Boot paths

1. **Debian Fusion Host** (normal) — seal + hostd always on  
2. **VECTORD X solo** — GRUB Multiboot2 bare metal  
3. **QEMU guest under Debian** — `run-fusion-guest.sh` (ivshmem + ISO)

## Law

Debian stays the body. VECTORD is the experimental mind.  
`kernel_init — AI NOT required` still holds inside VECTORD.
