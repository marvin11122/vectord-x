#include "vectord/arch.h"
#include "vectord/kernel.h"
#include "vectord/evidence.h"

/*
 * Phase 02: keep the long-mode GDT installed by boot/entry.asm.
 * Reloading GDT without a careful CS far-jump was faulting.
 * Full kernel-owned GDT+TSS lands in Phase 04 with ring3.
 */
void gdt_init(void)
{
    serial_puts("[gdt] using boot long-mode GDT (CS=0x08 DS=0x10)\n");
}
