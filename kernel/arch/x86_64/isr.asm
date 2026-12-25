; VECTORD X — interrupt stubs (x86_64 SysV)
; Each stub pushes dummy err if needed, then int_no, then jumps to common.

bits 64
section .text

extern isr_dispatch

%macro ISR_NOERR 1
global isr%1
isr%1:
    push qword 0
    push qword %1
    jmp isr_common
%endmacro

%macro ISR_ERR 1
global isr%1
isr%1:
    push qword %1
    jmp isr_common
%endmacro

; Exceptions 0-31
ISR_NOERR 0
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERR   8
ISR_NOERR 9
ISR_ERR   10
ISR_ERR   11
ISR_ERR   12
ISR_ERR   13
ISR_ERR   14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERR   17
ISR_NOERR 18
ISR_NOERR 19
ISR_NOERR 20
ISR_ERR   21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_NOERR 29
ISR_ERR   30
ISR_NOERR 31

; IRQ 0-15 → vectors 32-47
%assign i 32
%rep 16
ISR_NOERR i
%assign i i+1
%endrep

; Vectors 48–255: IDT points at isr0 (safe default). Distinct stubs = Phase 04+.

global isr_common
isr_common:
    ; save GPRs (order matches interrupt_frame_t: r15..rax at low addr)
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    mov rdi, rsp              ; arg0 = interrupt_frame_t*

    ; SysV AMD64: at CALL, %rsp must be 16-byte aligned (0 mod 16).
    ; After CALL, entry has %rsp ≡ 8 (mod 16).
    ; Wrong pattern: and+push leaves rsp≡8 before call.
    mov rax, rsp              ; original frame pointer (also in rdi)
    and rsp, ~0xF             ; align down → 0 mod 16
    sub rsp, 16               ; 16-byte save slot, still 0 mod 16
    mov [rsp], rax            ; store old rsp
    cld
    call isr_dispatch
    mov rsp, [rsp]            ; restore pre-align stack (points at r15)

    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax

    add rsp, 16               ; pop int_no + err
    iretq
