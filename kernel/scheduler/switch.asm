; void context_switch(vx_context_t *old, vx_context_t *new);
; rdi=old rsi=new — SysV
bits 64
section .text
global context_switch

context_switch:
    ; save callee-saved of old
    mov [rdi + 0x00], r15
    mov [rdi + 0x08], r14
    mov [rdi + 0x10], r13
    mov [rdi + 0x18], r12
    mov [rdi + 0x20], rbx
    mov [rdi + 0x28], rbp
    pop rax                 ; return IP of caller
    mov [rdi + 0x30], rax   ; rip
    mov [rdi + 0x38], rsp   ; rsp after pop

    ; restore new
    mov r15, [rsi + 0x00]
    mov r14, [rsi + 0x08]
    mov r13, [rsi + 0x10]
    mov r12, [rsi + 0x18]
    mov rbx, [rsi + 0x20]
    mov rbp, [rsi + 0x28]
    mov rsp, [rsi + 0x38]
    mov rax, [rsi + 0x30]
    push rax
    ret
