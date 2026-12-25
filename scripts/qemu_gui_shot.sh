#!/usr/bin/env bash
# Boot ISO with VGA + VNC, capture screenshot via QEMU monitor
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build"
PROOF="$ROOT/proof"
ISO="$BUILD/vectord-x.iso"
mkdir -p "$PROOF"

if [[ ! -f "$ISO" ]]; then
  echo "make iso first"; exit 2
fi

# Free VNC port
VNC_PORT=5907
MON_SOCK="$PROOF/qemu-mon.sock"
rm -f "$MON_SOCK" "$PROOF/gui-shot.ppm" "$PROOF/gui-shot.png"

qemu-system-x86_64 \
  -cdrom "$ISO" \
  -boot d \
  -m 256M \
  -vga std \
  -display vnc=127.0.0.1:$((VNC_PORT - 5900)) \
  -serial file:"$PROOF/qemu-gui-serial.log" \
  -monitor unix:"$MON_SOCK",server,nowait \
  -no-reboot \
  -daemonize \
  -pidfile "$PROOF/qemu-gui.pid"

sleep 4
# screendump via monitor
if [[ -S "$MON_SOCK" ]]; then
  printf 'screendump %s\n' "$PROOF/gui-shot.ppm" | socat - UNIX-CONNECT:"$MON_SOCK" || \
  printf 'screendump %s\n' "$PROOF/gui-shot.ppm" | nc -U "$MON_SOCK" || true
  sleep 1
fi

# convert if tools exist
if [[ -f "$PROOF/gui-shot.ppm" ]]; then
  if command -v convert >/dev/null 2>&1; then
    convert "$PROOF/gui-shot.ppm" "$PROOF/gui-shot.png" || true
  elif command -v pnmtopng >/dev/null 2>&1; then
    pnmtopng "$PROOF/gui-shot.ppm" > "$PROOF/gui-shot.png" || true
  elif command -v python3 >/dev/null 2>&1; then
    python3 - <<'PY'
from pathlib import Path
try:
    from PIL import Image
    im = Image.open("/opt/vectord-x/proof/gui-shot.ppm")
    im.save("/opt/vectord-x/proof/gui-shot.png")
    print("png ok", im.size)
except Exception as e:
    print("png convert skip:", e)
PY
  fi
fi

# stop qemu
if [[ -f "$PROOF/qemu-gui.pid" ]]; then
  kill "$(cat "$PROOF/qemu-gui.pid")" 2>/dev/null || true
  rm -f "$PROOF/qemu-gui.pid"
fi

ls -la "$PROOF"/gui-shot* "$PROOF"/qemu-gui-serial.log 2>/dev/null || true
echo "serial:"
head -40 "$PROOF/qemu-gui-serial.log" 2>/dev/null || true
