#include "vectord/arch.h"
#include "vectord/kernel.h"
#include "vectord/evidence.h"
#include "vectord/version.h"

extern void irq_set_pf_recover(u64 rip);
extern void irq_set_expect(int vec);
extern void vga_puts(const char *s);

void irq_disable(void)
{
    __asm__ volatile ("cli");
}

void irq_enable(void)
{
    __asm__ volatile ("sti");
}

void interrupt_init(void)
{
    serial_puts("[irq] === Phase 02 interrupt foundation ===\n");
    serial_puts("[irq] step gdt\n");
    gdt_init();
    serial_puts("[irq] step idt\n");
    idt_init();
    serial_puts("[irq] step pic\n");
    pic_init();
    serial_puts("[irq] step pit\n");
    pit_init(100);
    serial_puts("[irq] GDT+IDT+PIC+PIT ready (IF off until tests)\n");
    evidence_emit(VX_SUB_IRQ, VX_EV_INIT, 0, VX_EV_FLAG_OK, 2, 0);
}

static void test_int3(void)
{
    serial_puts("[test] INT3 breakpoint... ");
    irq_set_expect(3);
    __asm__ volatile ("int3");
    if (irq_stats()->int3_hits > 0) {
        serial_puts("OK\n");
        serial_puts("VECTORD_X_PROOF_INT3_PASS\n");
    } else
        serial_puts("FAIL\n");
}

static void test_ud(void)
{
    serial_puts("[test] #UD invalid opcode (ud2)... ");
    irq_set_expect(6);
    __asm__ volatile ("ud2");
    if (irq_stats()->ud_hits > 0) {
        serial_puts("OK\n");
        serial_puts("VECTORD_X_PROOF_UD_PASS\n");
    } else
        serial_puts("FAIL\n");
}

static void test_pf(void)
{
    serial_puts("[test] #PF page fault @0x80000000... ");
    u64 recover;
    __asm__ volatile ("lea 1f(%%rip), %0" : "=r"(recover));
    irq_set_pf_recover(recover);
    irq_set_expect(14);
    __asm__ volatile (
        "movq $0x80000000, %%rax\n\t"
        "movq (%%rax), %%rbx\n\t"
        "1:\n\t"
        :
        :
        : "rax", "rbx", "memory"
    );
    if (irq_stats()->pf_hits > 0 && irq_stats()->last_cr2 == 0x80000000ULL) {
        serial_puts("OK cr2=");
        serial_puthex(irq_stats()->last_cr2);
        serial_puts("\n");
        serial_puts("VECTORD_X_PROOF_PF_PASS\n");
    } else {
        serial_puts("FAIL cr2=");
        serial_puthex(irq_stats()->last_cr2);
        serial_puts(" hits=");
        serial_putdec(irq_stats()->pf_hits);
        serial_puts("\n");
    }
}

static void test_timer(void)
{
    serial_puts("[test] PIT timer IRQs (need >=5)... ");
    u64 start = irq_stats()->timer_ticks;
    irq_enable();
    u64 spins = 0;
    while (irq_stats()->timer_ticks < start + 5 && spins < 500000000ULL)
        spins++;
    irq_disable();

    u64 got = irq_stats()->timer_ticks - start;
    if (got >= 5 && irq_stats()->pic_eoi_count >= 5) {
        serial_puts("OK ticks=");
        serial_putdec(got);
        serial_puts(" eoi=");
        serial_putdec(irq_stats()->pic_eoi_count);
        serial_puts("\n");
        serial_puts("VECTORD_X_PROOF_TIMER_PASS\n");
    } else {
        serial_puts("FAIL ticks=");
        serial_putdec(got);
        serial_puts(" eoi=");
        serial_putdec(irq_stats()->pic_eoi_count);
        serial_puts("\n");
    }
}

void irq_run_phase02_tests(void)
{
    serial_puts("\n[irq] --- Phase 02 functional tests ---\n");
    vga_puts("  [irq] Phase 02 tests running...\n");

    test_int3();
    test_ud();
    test_pf();
    test_timer();
    irq_enable();

    const irq_stats_t *s = irq_stats();
    int ok = (s->int3_hits > 0) && (s->ud_hits > 0) && (s->pf_hits > 0)
             && (s->timer_ticks >= 5) && (s->pic_eoi_count >= 5);

    serial_puts("[irq] stats: int3=");
    serial_putdec(s->int3_hits);
    serial_puts(" ud=");
    serial_putdec(s->ud_hits);
    serial_puts(" pf=");
    serial_putdec(s->pf_hits);
    serial_puts(" timer=");
    serial_putdec(s->timer_ticks);
    serial_puts(" eoi=");
    serial_putdec(s->pic_eoi_count);
    serial_puts("\n");

    if (ok) {
        serial_puts("[boot] PHASE 02 OK - interrupts foundation\n");
        serial_puts("VECTORD_X_PROOF_PHASE02_PASS\n");
        vga_puts("  [irq] PHASE 02 PASS\n");
    } else {
        serial_puts("[boot] PHASE 02 FAIL\n");
        serial_puts("VECTORD_X_PROOF_PHASE02_FAIL\n");
        vga_puts("  [irq] PHASE 02 FAIL\n");
    }
}
