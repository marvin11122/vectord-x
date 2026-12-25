#!/usr/bin/env bash
# Boot VECTORD X Fusion Kernel as QEMU guest under Debian host,
# with IVSHMEM synapse backed by /dev/shm/vectord_fusion
set -euo pipefail
ROOT=/opt/vectord-fusion
ISO="${1:-}"
ELF="$ROOT/bin/vectord-x.elf"
SHM=/dev/shm/vectord_fusion

# Ensure seal + shm exist
"$ROOT/bin/fusion-seal-write"

if [[ -z "$ISO" ]]; then
  # Build ISO on the fly if missing
  VX=/tmp/opencode/vectord-x
  if [[ -f $VX/build/vectord-x.iso ]]; then
    ISO=$VX/build/vectord-x.iso
  else
    echo "need ISO path or make -C /tmp/opencode/vectord-x iso"
    exit 2
  fi
fi

# ivshmem-plain shares POSIX file with guest as PCI device
# Guest still uses loopback until PCI ivshmem driver exists;
# host hostd serves both phys + posix for progressive integration.
exec qemu-system-x86_64 \
  -machine q35 \
  -m 256M \
  -cdrom "$ISO" \
  -boot d \
  -object memory-backend-file,id=fusemem,size=4M,mem-path="$SHM",share=on \
  -device ivshmem-plain,memdev=fusemem \
  -serial mon:stdio \
  -nographic \
  -no-reboot \
  -name "VECTORD-X-FUSION-GUEST"
