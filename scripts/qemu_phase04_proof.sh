#!/usr/bin/env bash
# Phase 04 — Fusion Kernel proof
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build"
PROOF="$ROOT/proof"
ISO="$BUILD/vectord-x.iso"
LOG="$PROOF/qemu-phase04-serial.log"
mkdir -p "$PROOF"
[[ -f "$ISO" ]] || { echo "make iso first"; exit 2; }
rm -f "$LOG"

set +e
timeout 30s qemu-system-x86_64 \
  -cdrom "$ISO" -boot d -m 256M \
  -nographic -serial mon:stdio -no-reboot -display none \
  2>&1 | tee "$LOG"
qemu_rc=${PIPESTATUS[0]}
set -e

pass=0; fail=0
check() {
  local n="$1" p="$2"
  if grep -Fq "$p" "$LOG"; then echo "  PASS  $n"; pass=$((pass+1))
  else echo "  FAIL  $n ($p)"; fail=$((fail+1)); fi
}

echo "==== PHASE 04 FUSION KERNEL PROOF ===="
check "phase01"            "VECTORD_X_PROOF_PHASE01_PASS"
check "phase02"            "VECTORD_X_PROOF_PHASE02_PASS"
check "phase03"            "VECTORD_X_PROOF_PHASE03_PASS"
check "sched spawn"        "VECTORD_X_PROOF_SCHED_SPAWN_PASS"
check "sched ctx"          "VECTORD_X_PROOF_SCHED_CTX_PASS"
check "sched tick"         "VECTORD_X_PROOF_SCHED_TICK_PASS"
check "vecoshm ping"       "VECTORD_X_PROOF_VECOSHM_PING_PASS"
check "fusion clifford"    "VECTORD_X_PROOF_FUSION_CLIFFORD_PASS"
check "fusion tick"        "VECTORD_X_PROOF_FUSION_TICK_PASS"
check "phase04"            "VECTORD_X_PROOF_PHASE04_PASS"
check "fusion online"      "FUSION KERNEL ONLINE"
check "heartbeat fusion"   "[hb] timer="

if grep -Fq "VECTORD_X_PROOF_PHASE04_FAIL" "$LOG"; then
  echo "  FAIL  explicit PHASE04_FAIL marker"; fail=$((fail+1))
fi
if grep -qiE 'triple fault|\*\*\* VECTORD X PANIC' "$LOG"; then
  echo "  FAIL  panic/triple-fault"; fail=$((fail+1))
fi

echo "---- score $pass passed, $fail failed ----"
if [[ "$fail" -eq 0 ]]; then
  echo "PHASE04_PROOF=PASS" | tee "$PROOF/phase04.result"
  echo "PHASE01_PROOF=PASS" > "$PROOF/phase01.result"
  echo "PHASE02_PROOF=PASS" > "$PROOF/phase02.result"
  echo "PHASE03_PROOF=PASS" > "$PROOF/phase03.result"
  grep -E 'PROOF_|PHASE 0|\[fusion\]|\[sched\]|\[vecoshm\]|FUSION KERNEL' "$LOG" | head -40
  exit 0
fi
echo "PHASE04_PROOF=FAIL" | tee "$PROOF/phase04.result"
tail -80 "$LOG"
exit 1
