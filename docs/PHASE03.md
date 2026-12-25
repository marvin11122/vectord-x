# Phase 03 — Memory Management & Paging

**Status: PASS** (12/12 QEMU functional)

## Delivered
- Multiboot2 memory map parse (7 regions / ~255 MiB usable in QEMU)
- Frame allocator (bitmap, reserved low 2MiB + kernel image)
- CR3 migration with identity 0–1GiB, kernel stays mapped
- CR0.WP + EFER.NXE
- 4K map/unmap with 2MiB→4K split
- Heap (kmalloc/kfree, magic + coalesce)
- Guard page + CR2 diagnostics

## Gate markers
MMAP FRAMES RESERVED MAP PERM HEAP GUARD CR2 + PHASE03_PASS

## Bugs fixed
1. Supervisor RO ignored without CR0.WP
2. page_unmap on 2MiB PSE needed split first

## P1 audit follow-up (post-hardening)

- Fail-closed mmap (no synthetic 128MiB)
- frame_free refuses non-AVAILABLE + kernel reserved
- ISR SysV stack align (16-byte slot, not push-after-and)
- VECOSHM magic = LE `" VECOSHM"` (`0x4D48534F43455620`) + independent host tests
- CI workflow: `.github/workflows/qemu-proof.yml`
