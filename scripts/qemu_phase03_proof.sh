#!/usr/bin/env bash
# Phase 03 proof: memory map, frames, paging CR3, heap, permissions, guard, CR2
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build"
PROOF="$ROOT/proof"
ISO="$BUILD/vectord-x.iso"
LOG="$PROOF/qemu-phase03-serial.log"
mkdir -p "$PROOF"
[[ -f "$ISO" ]] || { echo "make iso first"; exit 2; }
rm -f "$LOG"

set +e
timeout 25s qemu-system-x86_64 \
  -cdrom "$ISO" -boot d -m 256M \
  -nographic -serial mon:stdio -no-reboot -display none \
  2>&1 | tee "$LOG"
qemu_rc=${PIPESTATUS[0]}
set -e

pass=0; fail=0
# Fixed-string match: patterns like "[hb] timer=" must NOT be BRE char-classes
check() {
  local n="$1" p="$2"
  if grep -Fq "$p" "$LOG"; then echo "  PASS  $n"; pass=$((pass+1))
  else echo "  FAIL  $n ($p)"; fail=$((fail+1)); fi
}

echo "==== PHASE 03 FUNCTIONAL PROOF ===="
check "BUILD runtime boot"       "VECTORD_X_PROOF_PHASE01_PASS"
check "IRQ foundation still"     "VECTORD_X_PROOF_PHASE02_PASS"
check "memory map"               "VECTORD_X_PROOF_MMAP_PASS"
check "frame alloc/free"         "VECTORD_X_PROOF_FRAMES_PASS"
check "reserved frames"          "VECTORD_X_PROOF_RESERVED_PASS"
check "map/unmap"                "VECTORD_X_PROOF_MAP_PASS"
check "permissions"              "VECTORD_X_PROOF_PERM_PASS"
check "heap integrity"           "VECTORD_X_PROOF_HEAP_PASS"
check "guard page"               "VECTORD_X_PROOF_GUARD_PASS"
check "CR2 diagnostics"          "VECTORD_X_PROOF_CR2_PASS"
check "CR3 migration live"       "post-CR3 serial OK"
check "runtime heartbeat"        "[hb] timer="
check "PHASE03 complete"         "VECTORD_X_PROOF_PHASE03_PASS"

if grep -q 'VECTORD_X_PROOF_.*_FAIL' "$LOG"; then
  echo "  FAIL  explicit kernel proof failure marker"
  fail=$((fail+1))
fi
if grep -qiE 'triple fault|\*\*\* VECTORD X PANIC' "$LOG"; then
  echo "  FAIL  panic/triple-fault"
  fail=$((fail+1))
fi
if [[ "$qemu_rc" -ne 0 && "$qemu_rc" -ne 124 ]]; then
  echo "  FAIL  QEMU exit status=$qemu_rc"
  fail=$((fail+1))
fi

echo "---- score $pass passed, $fail failed ----"
if [[ "$fail" -eq 0 ]]; then
  echo "PHASE03_PROOF=PASS" | tee "$PROOF/phase03.result"
  echo "PHASE01_PROOF=PASS" > "$PROOF/phase01.result"
  echo "PHASE02_PROOF=PASS" > "$PROOF/phase02.result"
  grep -E 'PROOF_|PHASE 0|\[mmap\]|\[frames\]|\[paging\]|\[heap\]|\[test\]|CR3' "$LOG" | head -50
  exit 0
fi
echo "PHASE03_PROOF=FAIL" | tee "$PROOF/phase03.result"
tail -80 "$LOG"
exit 1
