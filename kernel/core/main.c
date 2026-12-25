/*
 * VECTORD X — kernel core
 * RULE: Cognitive runtime must NEVER be required for boot/mm/irq/sched.
 * Phase 01: boot + serial + VGA
 * Phase 02: IDT/PIC/PIT
 * Phase 03: mmap + frames + paging CR3 + heap
 */
#include "vectord/kernel.h"
#include "vectord/evidence.h"
#include "vectord/vecoshm.h"
#include "vectord/arch.h"
#include "vectord/mm.h"

static vectord_system_state_t g_state;

__attribute__((weak)) void scheduler_init(void) {}
__attribute__((weak)) void ipc_init(void) {}

extern void vga_banner(void);
extern void vga_puts(const char *s);

const vectord_system_state_t *kernel_state(void)
{
    return &g_state;
}

static void banner(void)
{
    serial_puts("\n");
    serial_puts("+------------------------------------------+\n");
    serial_puts("|  VECTORD X - Cognitive Systems Kernel    |\n");
    serial_puts("|  ");
    serial_puts(VECTORD_X_VERSION);
    serial_puts("  arch=");
    serial_puts(VECTORD_X_ARCH);
    serial_puts("           |\n");
    serial_puts("+------------------------------------------+\n");
}

static void print_state(void)
{
    serial_puts("[state] phase=");
    serial_putdec(g_state.phase);
    serial_puts(" flags=");
    serial_puthex(g_state.flags);
    serial_puts(" mem_free=");
    serial_putdec(g_state.free_memory);
    serial_puts("/");
    serial_putdec(g_state.total_memory);
    serial_puts(" irq_timer=");
    serial_putdec(irq_stats()->timer_ticks);
    serial_puts(" evidence_seq=");
    serial_putdec(evidence_sequence());
    serial_puts("\n");
}

void kernel_init(void)
{
    serial_init();
    g_state.flags |= VX_SYS_FLAG_SERIAL;
    evidence_init();

    banner();
    vga_banner();
    serial_puts("[boot] serial ready\n");
    serial_puts("[boot] kernel_init - AI NOT required\n");

    /* Phase 03 memory stack (map/frames/paging/heap) */
    memory_init();
    g_state.flags |= VX_SYS_FLAG_MM;
    g_state.total_memory = phys_total_bytes();
    g_state.free_memory = phys_free_bytes();

    void *p = phys_alloc(4096, 4096);
    if (!p)
        panic("phys_alloc smoke failed");
    frame_free((u64)(uintptr_t)p);
    g_state.free_memory = phys_free_bytes();

    g_state.phase = 1;
    serial_puts("[boot] PHASE 01 OK - boot+serial+mm foundation\n");
    serial_puts("VECTORD_X_PROOF_PHASE01_PASS\n");
    serial_puts("[boot] VECOSHM contract version=");
    serial_putdec(VECOSHM_VERSION);
    serial_puts(" magic=");
    serial_puthex(VECOSHM_MAGIC_U64);
    serial_puts(" (\" VECOSHM\" LE)\n");
    vga_puts("  [mm] frames+paging+heap ready\n");

    /* Phase 02 — interrupts (needed before PF-based mm tests) */
    interrupt_init();
    g_state.flags |= VX_SYS_FLAG_IRQ;
    irq_run_phase02_tests();
    g_state.phase = 2;

    /* Phase 03 functional proofs (PF needs IDT) */
    mm_run_phase03_tests();
    g_state.phase = 3;
    g_state.free_memory = phys_free_bytes();

    evidence_emit(VX_SUB_BOOT, VX_EV_READY, 0, VX_EV_FLAG_OK, g_state.phase, g_state.flags);
    print_state();
}

void kernel_run(void)
{
    u64 last_print = 0;
    for (;;) {
        g_state.uptime_ticks = irq_stats()->timer_ticks;
        u64 t = g_state.uptime_ticks;
        if (t >= last_print + 50) {
            last_print = t;
            serial_puts("[hb] timer=");
            serial_putdec(t);
            serial_puts(" frames_free=");
            serial_putdec(frames_free_count());
            serial_puts(" seq=");
            serial_putdec(evidence_sequence());
            serial_puts("\n");
        }
        __asm__ volatile ("hlt");
    }
}

void kernel_main(u32 mb_magic, void *mb_info)
{
    mm_set_multiboot(mb_magic, mb_info);
    kernel_init();

    serial_puts("[boot] multiboot magic=");
    serial_puthex(mb_magic);
    serial_puts("\n");
    if (mb_magic != 0x2BADB002 && mb_magic != 0x36d76289)
        serial_puts("[boot] WARN: unexpected multiboot magic (continuing)\n");

    kernel_run();
}
