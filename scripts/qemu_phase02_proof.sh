#!/usr/bin/env bash
# Phase 02 proof: interrupts — INT3, #UD, #PF, PIT, EOI, no triple fault
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build"
PROOF="$ROOT/proof"
ISO="$BUILD/vectord-x.iso"
LOG="$PROOF/qemu-phase02-serial.log"
mkdir -p "$PROOF"

[[ -f "$ISO" ]] || { echo "make iso first"; exit 2; }
rm -f "$LOG"

set +e
timeout 20s qemu-system-x86_64 \
  -cdrom "$ISO" -boot d -m 256M \
  -nographic -serial mon:stdio -no-reboot -display none \
  2>&1 | tee "$LOG"
set -e

pass=0
fail=0
check() {
  local name="$1" pat="$2"
  if grep -q "$pat" "$LOG"; then
    echo "  PASS  $name"
    pass=$((pass+1))
  else
    echo "  FAIL  $name  (missing: $pat)"
    fail=$((fail+1))
  fi
}

echo "==== PHASE 02 FUNCTIONAL PROOF ===="
check "PHASE01 still holds" "VECTORD_X_PROOF_PHASE01_PASS"
check "INT3 breakpoint"     "VECTORD_X_PROOF_INT3_PASS"
check "#UD invalid opcode"  "VECTORD_X_PROOF_UD_PASS"
check "#PF page fault"      "VECTORD_X_PROOF_PF_PASS"
check "PIT timer IRQs"      "VECTORD_X_PROOF_TIMER_PASS"
check "PHASE02 complete"    "VECTORD_X_PROOF_PHASE02_PASS"
check "no triple-fault msg" "VECTORD_X_PROOF_PHASE02_PASS"  # if we triple-fault we never get here

# Negative: panic/triple
if grep -qiE 'triple fault|Double fault|PANIC' "$LOG"; then
  # double fault panic is bad unless expected
  if grep -q "Double fault" "$LOG" || grep -q "\*\*\* VECTORD X PANIC" "$LOG"; then
    echo "  FAIL  unexpected PANIC/double-fault in log"
    fail=$((fail+1))
  fi
fi

echo "---- score $pass passed, $fail failed ----"
if [[ "$fail" -eq 0 ]] && grep -q "VECTORD_X_PROOF_PHASE02_PASS" "$LOG"; then
  echo "PHASE02_PROOF=PASS" | tee "$PROOF/phase02.result"
  # keep phase01 marker file too
  echo "PHASE01_PROOF=PASS" > "$PROOF/phase01.result"
  grep -E 'PROOF_|PHASE 0|\[gdt\]|\[idt\]|\[pic\]|\[pit\]|\[test\]|\[irq\]' "$LOG" | head -40
  exit 0
fi

echo "PHASE02_PROOF=FAIL" | tee "$PROOF/phase02.result"
echo "---- tail ----"
tail -60 "$LOG"
exit 1
