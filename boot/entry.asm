; VECTORD X boot entry — 32-bit protected mode → 64-bit long mode → kernel_main
bits 32
section .text.boot
global _start
extern kernel_main
extern __stack_top
extern __bss_start
extern __bss_end

_start:
    cli
    mov esp, stack32_top

    ; save multiboot info (eax=magic, ebx=info) on stack for later
    push ebx
    push eax

    ; clear BSS
    mov edi, __bss_start
    mov ecx, __bss_end
    sub ecx, edi
    xor eax, eax
    rep stosb

    pop eax
    pop ebx
    mov [mb_magic], eax
    mov [mb_info], ebx

    ; check CPUID long mode
    mov eax, 0x80000000
    cpuid
    cmp eax, 0x80000001
    jb .no_long

    mov eax, 0x80000001
    cpuid
    test edx, 1 << 29
    jz .no_long

    ; set up page tables identity 0-1GiB (2MiB pages)
    call setup_paging

    ; enable PAE
    mov eax, cr4
    or eax, 1 << 5
    mov cr4, eax

    ; load PML4
    mov eax, pml4
    mov cr3, eax

    ; enable long mode in EFER
    mov ecx, 0xC0000080
    rdmsr
    or eax, 1 << 8
    wrmsr

    ; enable paging + protected
    mov eax, cr0
    or eax, 1 << 31
    mov cr0, eax

    lgdt [gdt64_ptr]
    jmp 0x08:long_entry

.no_long:
    ; fallback: stay 32-bit and call a panic serial loop
    mov esi, msg_no_lm
.hang32:
    lodsb
    test al, al
    jz .spin
    mov dx, 0x3F8
    out dx, al
    jmp .hang32
.spin:
    hlt
    jmp .spin

setup_paging:
    ; zero tables
    mov edi, pml4
    mov ecx, (4096 * 4) / 4
    xor eax, eax
    rep stosd

    ; pml4[0] -> pdpt
    mov eax, pdpt
    or eax, 0x03
    mov [pml4], eax

    ; pdpt[0] -> pd
    mov eax, pd
    or eax, 0x03
    mov [pdpt], eax

    ; pd: 512 x 2MiB = 1GiB identity map
    mov edi, pd
    mov eax, 0x00000083          ; present|rw|PS
    mov ecx, 512
.map:
    mov [edi], eax
    add eax, 0x200000
    add edi, 8
    loop .map
    ret

bits 64
long_entry:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax

    mov rsp, __stack_top
    xor rbp, rbp

    ; multiboot args for C: rdi=magic, rsi=info (SysV)
    mov edi, dword [mb_magic]
    mov esi, dword [mb_info]
    call kernel_main

.halt:
    cli
    hlt
    jmp .halt

bits 32
section .data
msg_no_lm: db "VECTORD X: CPU lacks long mode", 10, 0
mb_magic: dd 0
mb_info:  dd 0

align 16
gdt64:
    dq 0
    dq 0x00AF9A000000FFFF    ; code 64
    dq 0x00AF92000000FFFF    ; data 64
gdt64_ptr:
    dw gdt64_end - gdt64 - 1
    dq gdt64
gdt64_end:

align 16
stack32: times 4096 db 0
stack32_top:

section .bss
align 4096
pml4: resb 4096
pdpt: resb 4096
pd:   resb 4096
