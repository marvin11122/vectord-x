#!/usr/bin/env bash
# Install Linux × VECTORD X Fusion onto AETHERION (Debian host)
set -euo pipefail
ROOT=/opt/vectord-fusion
echo "== VECTORD X Linux Fusion installer =="

# Build host tools
gcc -O2 -Wall -o "$ROOT/bin/fusion-seal-write" "$ROOT/bin/fusion-seal-write.c"
gcc -O2 -Wall -o "$ROOT/bin/fusion-hostd" "$ROOT/bin/fusion-hostd.c"
chmod 755 "$ROOT/bin/fusion-seal-write" "$ROOT/bin/fusion-hostd" \
          "$ROOT/qemu/run-fusion-guest.sh" "$ROOT/bin/install-fusion.sh"

# Install kernel ELF for GRUB Multiboot2
install -m 0644 "$ROOT/bin/vectord-x.elf" /boot/vectord-x-fusion.elf
ls -la /boot/vectord-x-fusion.elf

# GRUB fusion submenu (idempotent)
install -m 0755 "$ROOT/grub/45_vectord_x_fusion" /etc/grub.d/45_vectord_x_fusion
/usr/sbin/grub-mkconfig -o /boot/grub/grub.cfg

# systemd host servant
install -m 0644 "$ROOT/systemd/vectord-fusion-host.service" \
  /etc/systemd/system/vectord-fusion-host.service
systemctl daemon-reload
systemctl enable vectord-fusion-host.service
systemctl restart vectord-fusion-host.service

# Write seal now
"$ROOT/bin/fusion-seal-write"

# Verify
systemctl is-active vectord-fusion-host.service
python3 - <<'PY'
import os,struct
fd=os.open('/dev/mem',os.O_RDONLY)
page=os.pread(fd,4096,0x20000000)
os.close(fd)
magic=struct.unpack_from('<Q',page,0)[0]
seal_m=struct.unpack_from('<Q',page,2048)[0]
lab=page[2048+24:2048+24+32].split(b'\0')[0].decode()
bond=page[2048+24+32:2048+24+32+64].split(b'\0')[0].decode()
frm=page[2048+24+32+64:2048+24+32+64+32].split(b'\0')[0].decode()
print(f"VECOSHM magic=0x{magic:016x}")
print(f"SEAL magic=0x{seal_m:016x}")
print(f"lab={lab}")
print(f"from={frm}")
print(f"bond={bond}")
PY

echo ""
echo "OK — Fusion installed."
echo "  GRUB: submenu 'VECTORD X · Linux Fusion'"
echo "  Host: systemctl status vectord-fusion-host"
echo "  Guest QEMU: $ROOT/qemu/run-fusion-guest.sh"
echo "  Standalone VECTORD: pick GRUB entry Multiboot2"
