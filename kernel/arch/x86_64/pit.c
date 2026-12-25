#include "vectord/arch.h"
#include "vectord/kernel.h"

#define PIT_CH0 0x40
#define PIT_CMD 0x43
#define PIT_INPUT_HZ 1193182u

void pit_init(u32 hz)
{
    if (hz < 18)
        hz = 18;
    if (hz > 1000)
        hz = 1000;
    u32 div = PIT_INPUT_HZ / hz;
    if (div == 0)
        div = 1;

    outb(PIT_CMD, 0x36); /* ch0, lobyte/hibyte, mode 3 */
    outb(PIT_CH0, (u8)(div & 0xFF));
    outb(PIT_CH0, (u8)((div >> 8) & 0xFF));

    serial_puts("[pit] channel0 hz=");
    serial_putdec(hz);
    serial_puts(" divisor=");
    serial_putdec(div);
    serial_puts("\n");
}
