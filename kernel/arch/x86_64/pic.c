#include "vectord/arch.h"
#include "vectord/kernel.h"

#define PIC1      0x20
#define PIC2      0xA0
#define PIC1_CMD  PIC1
#define PIC1_DATA (PIC1+1)
#define PIC2_CMD  PIC2
#define PIC2_DATA (PIC2+1)
#define PIC_EOI   0x20

void pic_init(void)
{
    u8 a1 = inb(PIC1_DATA);
    u8 a2 = inb(PIC2_DATA);

    /* start init */
    outb(PIC1_CMD, 0x11);
    outb(PIC2_CMD, 0x11);

    /* vector offset: master 0x20, slave 0x28 */
    outb(PIC1_DATA, 0x20);
    outb(PIC2_DATA, 0x28);

    /* cascade */
    outb(PIC1_DATA, 0x04);
    outb(PIC2_DATA, 0x02);

    /* 8086 mode */
    outb(PIC1_DATA, 0x01);
    outb(PIC2_DATA, 0x01);

    /* mask all then unmask timer + cascade */
    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
    outb(PIC1_DATA, 0xFE); /* unmask IRQ0 only (timer); bit0=0 */
    /* keep cascade unmasked on master for slave — not needed if only IRQ0 */
    (void)a1; (void)a2;

    serial_puts("[pic] 8259 remapped to 0x20-0x2F, IRQ0 unmasked\n");
}

void pic_eoi(u8 irq)
{
    if (irq >= 8)
        outb(PIC2_CMD, PIC_EOI);
    outb(PIC1_CMD, PIC_EOI);
}

void pic_mask_all(void)
{
    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
}
