/* Classic VGA text mode 80x25 @ 0xB8000 — for real screenshots */
#include "vectord/kernel.h"

#define VGA_W 80
#define VGA_H 25
#define VGA_MEM ((volatile u16 *)(uintptr_t)0xB8000)

static int cx, cy;
static u8 color = 0x0B; /* cyan on black */

static void vga_put_at(int x, int y, char c, u8 attr)
{
    if (x < 0 || y < 0 || x >= VGA_W || y >= VGA_H)
        return;
    VGA_MEM[y * VGA_W + x] = (u16)c | ((u16)attr << 8);
}

void vga_clear(u8 attr)
{
    for (int y = 0; y < VGA_H; y++)
        for (int x = 0; x < VGA_W; x++)
            vga_put_at(x, y, ' ', attr);
    cx = cy = 0;
    color = attr;
}

void vga_putc(char c)
{
    if (c == '\n') {
        cx = 0;
        cy++;
        if (cy >= VGA_H)
            cy = 0;
        return;
    }
    if (c == '\r') {
        cx = 0;
        return;
    }
    vga_put_at(cx, cy, c, color);
    if (++cx >= VGA_W) {
        cx = 0;
        if (++cy >= VGA_H)
            cy = 0;
    }
}

void vga_puts(const char *s)
{
    if (!s)
        return;
    while (*s)
        vga_putc(*s++);
}

void vga_banner(void)
{
    /* ASCII only — VGA codepage is not UTF-8 */
    vga_clear(0x1F); /* white on blue */
    color = 0x1E;    /* yellow on blue */
    vga_puts("\n");
    vga_puts("  ==============================================\n");
    vga_puts("   VECTORD X  -  Cognitive Systems Kernel\n");
    vga_puts("   ");
    vga_puts(VECTORD_X_VERSION);
    vga_puts("   arch=");
    vga_puts(VECTORD_X_ARCH);
    vga_puts("\n");
    vga_puts("  ==============================================\n\n");
    color = 0x1A; /* green on blue */
    vga_puts("  [boot] serial + VGA ready\n");
    vga_puts("  [boot] AI NOT required for kernel core\n");
    vga_puts("  [boot] PHASE 01 OK\n");
    vga_puts("  [boot] VECOSHM ABI v2\n\n");
    color = 0x1B;
    vga_puts("  AETHERION research system - QEMU proof\n");
}
