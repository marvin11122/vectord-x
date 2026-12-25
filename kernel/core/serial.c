#include "vectord/kernel.h"

#define COM1 0x3F8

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

void serial_init(void)
{
    outb(COM1 + 1, 0x00);    /* disable IRQs */
    outb(COM1 + 3, 0x80);    /* DLAB */
    outb(COM1 + 0, 0x03);    /* 38400 baud divisor lo */
    outb(COM1 + 1, 0x00);    /* hi */
    outb(COM1 + 3, 0x03);    /* 8N1 */
    outb(COM1 + 2, 0xC7);    /* FIFO */
    outb(COM1 + 4, 0x0B);    /* IRQs enabled, RTS/DSR */
}

void serial_putc(char c)
{
    if (c == '\n')
        serial_putc('\r');
    while ((inb(COM1 + 5) & 0x20) == 0)
        ;
    outb(COM1, (u8)c);
}

void serial_puts(const char *s)
{
    if (!s)
        return;
    while (*s)
        serial_putc(*s++);
}

void serial_puthex(u64 v)
{
    static const char H[] = "0123456789ABCDEF";
    serial_puts("0x");
    for (int i = 60; i >= 0; i -= 4)
        serial_putc(H[(v >> i) & 0xF]);
}

void serial_putdec(u64 v)
{
    char buf[32];
    int i = 0;
    if (v == 0) {
        serial_putc('0');
        return;
    }
    while (v > 0 && i < 31) {
        buf[i++] = (char)('0' + (v % 10));
        v /= 10;
    }
    while (i--)
        serial_putc(buf[i]);
}
