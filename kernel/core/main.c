/*
 * VECTORD X — Fusion Kernel
 * Law: kernel_init — AI NOT required
 *
 * Phase 01 boot · 02 IRQ · 03 MM · 04 Fusion (sched + VECOSHM + tick)
 */
#include "vectord/kernel.h"
#include "vectord/evidence.h"
#include "vectord/vecoshm.h"
#include "vectord/arch.h"
#include "vectord/mm.h"
#include "vectord/sched.h"
#include "vectord/fusion.h"

static vectord_system_state_t g_state;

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
    serial_puts("|  VECTORD X - FUSION KERNEL               |\n");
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
    serial_puts(" fusion_cycles=");
    serial_putdec(fusion_stats()->fusion_cycles);
    serial_puts(" shm_pongs=");
    serial_putdec(fusion_stats()->shm_pongs);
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
    serial_puts("[boot] building FUSION KERNEL stack...\n");

    memory_init();
    g_state.flags |= VX_SYS_FLAG_MM;
    g_state.total_memory = phys_total_bytes();
    g_state.free_memory = phys_free_bytes();

    void *p = phys_alloc(4096, 4096);
    if (!p)
        panic("phys_alloc smoke failed");
    frame_free((u64)(uintptr_t)p);

    g_state.phase = 1;
    serial_puts("[boot] PHASE 01 OK - boot+serial+mm foundation\n");
    serial_puts("VECTORD_X_PROOF_PHASE01_PASS\n");
    serial_puts("[boot] VECOSHM contract version=");
    serial_putdec(VECOSHM_VERSION);
    serial_puts(" magic=");
    serial_puthex(VECOSHM_MAGIC_U64);
    serial_puts(" (\" VECOSHM\" LE)\n");
    vga_puts("  [mm] frames+paging+heap ready\n");

    interrupt_init();
    g_state.flags |= VX_SYS_FLAG_IRQ;
    irq_run_phase02_tests();
    g_state.phase = 2;

    mm_run_phase03_tests();
    g_state.phase = 3;
    g_state.free_memory = phys_free_bytes();

    /* Phase 04 — Fusion Kernel */
    scheduler_init();
    g_state.flags |= VX_SYS_FLAG_SCHED;
    fusion_init();
    g_state.flags |= VX_SYS_FLAG_VECOSHM;
    fusion_run_phase04_tests();
    g_state.phase = 4;

    evidence_emit(VX_SUB_BOOT, VX_EV_READY, 0, VX_EV_FLAG_OK, g_state.phase, g_state.flags);
    print_state();
    serial_puts("[boot] FUSION KERNEL ONLINE\n");
    vga_puts("  [fusion] PHASE 04 ONLINE\n");
}

void kernel_run(void)
{
    /* Heartbeat on timer; fusion continues via explicit ticks in loop */
    u64 last = 0;
    irq_enable();
    for (;;) {
        g_state.uptime_ticks = irq_stats()->timer_ticks;
        /* background fusion quanta */
        fusion_tick();

        u64 t = g_state.uptime_ticks;
        if (t >= last + 50) {
            last = t;
            serial_puts("[hb] timer=");
            serial_putdec(t);
            serial_puts(" fusion=");
            serial_putdec(fusion_stats()->fusion_cycles);
            serial_puts(" pongs=");
            serial_putdec(fusion_stats()->shm_pongs);
            serial_puts(" clifford=");
            serial_putdec(fusion_stats()->clifford_ops);
            serial_puts(" tasks_sw=");
            serial_putdec(sched_switches());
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
