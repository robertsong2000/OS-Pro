#include "console.h"
#include "io.h"
#include "lib.h"

#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_MEMORY ((u16 *)0xB8000)
#define COM1 0x3F8

static int row;
static int col;
static u8 color = 0x0F;

static int serial_ready(void) {
    return inb(COM1 + 5) & 0x20;
}

static void serial_putc(char c) {
    for (int i = 0; i < 100000 && !serial_ready(); i++) {}
    outb(COM1, (u8)c);
}

static void vga_put_at(char c, int x, int y) {
    VGA_MEMORY[y * VGA_WIDTH + x] = ((u16)color << 8) | (u8)c;
}

static void scroll(void) {
    if (row < VGA_HEIGHT) return;
    for (int y = 1; y < VGA_HEIGHT; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            VGA_MEMORY[(y - 1) * VGA_WIDTH + x] = VGA_MEMORY[y * VGA_WIDTH + x];
        }
    }
    for (int x = 0; x < VGA_WIDTH; x++) vga_put_at(' ', x, VGA_HEIGHT - 1);
    row = VGA_HEIGHT - 1;
}

void console_init(void) {
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x03);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);
    outb(COM1 + 4, 0x0B);
    console_clear();
}

void console_clear(void) {
    row = 0;
    col = 0;
    for (int y = 0; y < VGA_HEIGHT; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) vga_put_at(' ', x, y);
    }
}

void console_putc(char c) {
    if (c == '\n') {
        serial_putc('\r');
        serial_putc('\n');
        col = 0;
        row++;
        scroll();
        return;
    }
    if (c == '\b') {
        if (col > 0) {
            col--;
            vga_put_at(' ', col, row);
            serial_putc('\b');
            serial_putc(' ');
            serial_putc('\b');
        }
        return;
    }
    serial_putc(c);
    vga_put_at(c, col, row);
    col++;
    if (col >= VGA_WIDTH) {
        col = 0;
        row++;
        scroll();
    }
}

void console_write(const char *s) {
    while (*s) console_putc(*s++);
}

void console_writeln(const char *s) {
    console_write(s);
    console_putc('\n');
}

void console_write_dec(u32 value) {
    char buf[12];
    u32_to_dec(value, buf);
    console_write(buf);
}

void console_write_hex(u32 value) {
    char buf[11];
    u32_to_hex(value, buf);
    console_write(buf);
}
