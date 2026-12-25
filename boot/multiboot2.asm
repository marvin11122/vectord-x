; VECTORD X — Multiboot2 header (32-bit entry, then long mode)
; Spec: https://www.gnu.org/software/grub/manual/multiboot2/

section .multiboot2
align 8

mb2_header_start:
    dd 0xE85250D6                ; magic
    dd 0                         ; architecture i386
    dd mb2_header_end - mb2_header_start
    dd -(0xE85250D6 + 0 + (mb2_header_end - mb2_header_start))

    ; end tag
    align 8
    dw 0
    dw 0
    dd 8
mb2_header_end:

; Also provide Multiboot1 for simpler QEMU -kernel paths
section .multiboot
align 4
    dd 0x1BADB002
    dd 0x00000003          ; align + meminfo
    dd -(0x1BADB002 + 0x00000003)
