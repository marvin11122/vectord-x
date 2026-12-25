/* x86_64 arch — GDT/IDT/PIC/PIT */
#ifndef VECTORD_ARCH_H
#define VECTORD_ARCH_H

#include "vectord/types.h"

/* Interrupt frame pushed by isr stubs + CPU */
typedef struct VECTORD_PACKED {
    u64 r15, r14, r13, r12, r11, r10, r9, r8;
    u64 rbp, rdi, rsi, rdx, rcx, rbx, rax;
    u64 int_no;
    u64 err_code;
    u64 rip;
    u64 cs;
    u64 rflags;
    u64 rsp;
    u64 ss;
} interrupt_frame_t;

typedef struct {
    u64 timer_ticks;
    u64 irq_count;
    u64 exception_count;
    u64 last_exception;
    u64 last_err;
    u64 last_cr2;
    u64 int3_hits;
    u64 ud_hits;
    u64 gp_hits;
    u64 pf_hits;
    u32 pic_eoi_count;
    u32 flags;
} irq_stats_t;

#define IRQ_FLAG_PIC_READY   (1u << 0)
#define IRQ_FLAG_PIT_READY   (1u << 1)
#define IRQ_FLAG_IDT_READY   (1u << 2)
#define IRQ_FLAG_GDT_READY   (1u << 3)
#define IRQ_FLAG_TESTS_DONE  (1u << 4)

void gdt_init(void);
void idt_init(void);
void pic_init(void);
void pit_init(u32 hz);
void interrupt_init(void);

void irq_enable(void);
void irq_disable(void);

const irq_stats_t *irq_stats(void);

/* Phase 02 self-tests (run with IF carefully) */
void irq_run_phase02_tests(void);

/* Port I/O */
static inline void outb(u16 port, u8 val)
{
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline u8 inb(u16 port)
{
    u8 r;
    __asm__ volatile ("inb %1, %0" : "=a"(r) : "Nd"(port));
    return r;
}
static inline void outw(u16 port, u16 val)
{
    __asm__ volatile ("outw %0, %1" : : "a"(val), "Nd"(port));
}
static inline u16 inw(u16 port)
{
    u16 r;
    __asm__ volatile ("inw %1, %0" : "=a"(r) : "Nd"(port));
    return r;
}

#endif
