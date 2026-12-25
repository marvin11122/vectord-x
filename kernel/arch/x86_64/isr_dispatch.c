#include "vectord/arch.h"
#include "vectord/kernel.h"
#include "vectord/evidence.h"

extern void pic_eoi(u8 irq);

static irq_stats_t stats;
static volatile int pf_recover;
static volatile u64 pf_recover_rip;
static volatile int test_expect; /* 3=BP 6=UD 13=GP 14=PF */

const irq_stats_t *irq_stats(void)
{
    return &stats;
}

void irq_set_pf_recover(u64 rip)
{
    pf_recover_rip = rip;
    pf_recover = 1;
}

void irq_set_expect(int vec)
{
    test_expect = vec;
}

static const char *exc_name(u64 n)
{
    static const char *names[] = {
        "#DE","#DB","NMI","#BP","#OF","#BR","#UD","#NM",
        "#DF","CSO","#TS","#NP","#SS","#GP","#PF","RES",
        "#MF","#AC","#MC","#XM","#VE","#CP"
    };
    if (n < 22)
        return names[n];
    return "EXC";
}

static void handle_exception(interrupt_frame_t *f)
{
    stats.exception_count++;
    stats.last_exception = f->int_no;
    stats.last_err = f->err_code;

    if (f->int_no == 3)
        stats.int3_hits++;
    else if (f->int_no == 6)
        stats.ud_hits++;
    else if (f->int_no == 13)
        stats.gp_hits++;
    else if (f->int_no == 14) {
        stats.pf_hits++;
        u64 cr2;
        __asm__ volatile ("mov %%cr2, %0" : "=r"(cr2));
        stats.last_cr2 = cr2;
    }

    evidence_emit(VX_SUB_IRQ, VX_EV_IRQ, (i32)f->int_no, VX_EV_FLAG_OK,
                  f->err_code, f->rip);

    /* Phase-02 controlled tests: recover instead of halt */
    if (test_expect && (int)f->int_no == test_expect) {
        if (f->int_no == 14 && pf_recover) {
            f->rip = pf_recover_rip;
            pf_recover = 0;
            test_expect = 0;
            return;
        }
        if (f->int_no == 3) {
            /* INT3: RIP already points past the 0xCC */
            test_expect = 0;
            return;
        }
        if (f->int_no == 6) {
            /* #UD: RIP points AT faulting insn — skip ud2 (2 bytes) */
            f->rip += 2;
            test_expect = 0;
            return;
        }
        if (f->int_no == 13) {
            test_expect = 0;
            return;
        }
    }

    if (f->int_no == 8) {
        serial_puts("[FATAL] double fault err=");
        serial_puthex(f->err_code);
        serial_puts("\n");
        panic("double fault");
    }

    /* Unexpected exception */
    if (f->int_no != 3) {
        serial_puts("[exc] ");
        serial_puts(exc_name(f->int_no));
        serial_puts(" vec=");
        serial_putdec(f->int_no);
        serial_puts(" err=");
        serial_puthex(f->err_code);
        serial_puts(" rip=");
        serial_puthex(f->rip);
        if (f->int_no == 14) {
            serial_puts(" cr2=");
            serial_puthex(stats.last_cr2);
        }
        serial_puts("\n");
        if (f->int_no == 13 || f->int_no == 14 || f->int_no == 6)
            panic("unexpected fault");
    }
}

static void handle_irq(interrupt_frame_t *f)
{
    u8 irq = (u8)(f->int_no - 32);
    stats.irq_count++;

    if (irq == 0) {
        stats.timer_ticks++;
        evidence_emit(VX_SUB_IRQ, VX_EV_IRQ, 0, VX_EV_FLAG_OK, stats.timer_ticks, 0);
        extern void sched_irq_hook(void);
        sched_irq_hook();
    }

    pic_eoi(irq);
    stats.pic_eoi_count++;
}

void isr_dispatch(interrupt_frame_t *f)
{
    if (f->int_no < 32)
        handle_exception(f);
    else if (f->int_no < 48)
        handle_irq(f);
}
