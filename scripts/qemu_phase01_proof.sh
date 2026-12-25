#!/usr/bin/env bash
# Phase 01 proof: GRUB ISO + QEMU serial scrape
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build"
PROOF="$ROOT/proof"
ISO="$BUILD/vectord-x.iso"
LOG="$PROOF/qemu-phase01-serial.log"
mkdir -p "$PROOF" "$BUILD"

if [[ ! -f "$ISO" ]]; then
  echo "missing ISO — run: make iso"
  exit 2
fi

rm -f "$LOG"
# Boot from CDROM via GRUB Multiboot2 (ELF64)
set +e
timeout 15s qemu-system-x86_64 \
  -cdrom "$ISO" \
  -boot d \
  -m 256M \
  -nographic \
  -serial mon:stdio \
  -no-reboot \
  -display none \
  2>&1 | tee "$LOG"
rc=${PIPESTATUS[0]}
set -e

if grep -q "VECTORD_X_PROOF_PHASE01_PASS" "$LOG"; then
  echo "PHASE01_PROOF=PASS" | tee "$PROOF/phase01.result"
  echo "---- key lines ----"
  grep -E 'VECTORD X|PHASE 01|VECTORD_X_PROOF|\[boot\]|\[mm\]|\[hb\]|multiboot|GRUB' "$LOG" | head -50
  exit 0
fi

echo "PHASE01_PROOF=FAIL (qemu_rc=$rc)" | tee "$PROOF/phase01.result"
echo "---- serial full ----"
cat "$LOG" || true
exit 1
