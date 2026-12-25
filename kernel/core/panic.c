#include "vectord/kernel.h"
#include "vectord/evidence.h"

void panic(const char *msg)
{
    serial_puts("\n*** VECTORD X PANIC ***\n");
    if (msg)
        serial_puts(msg);
    serial_puts("\n");
    evidence_emit(VX_SUB_PANIC, VX_EV_PANIC, -1, VX_EV_FLAG_ERR, 0, 0);
    for (;;) {
        __asm__ volatile ("cli; hlt");
    }
}
