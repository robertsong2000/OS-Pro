#include "keyboard.h"
#include "idt.h"
#include "io.h"
#include "console.h"

#define COM1 0x3F8
#define KEYBUF_SIZE 256

static volatile char keybuf[KEYBUF_SIZE];
static volatile int head;
static volatile int tail;

static const char scancode_map[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8',
    '9', '0', '-', '=', '\b', '\t', 'q', 'w', 'e', 'r',
    't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0,
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';',
    '\'', '`', 0, '\\', 'z', 'x', 'c', 'v', 'b', 'n',
    'm', ',', '.', '/', 0, '*', 0, ' ', 0
};

static void push_char(char c) {
    int next = (head + 1) % KEYBUF_SIZE;
    if (next == tail) return;
    keybuf[head] = c;
    head = next;
}

static int pop_char(void) {
    if (tail == head) return -1;
    char c = keybuf[tail];
    tail = (tail + 1) % KEYBUF_SIZE;
    return c;
}

static int serial_has_data(void) {
    return inb(COM1 + 5) & 1;
}

static int serial_read(void) {
    if (!serial_has_data()) return -1;
    return inb(COM1);
}

static void keyboard_callback(registers_t *regs) {
    (void)regs;
    u8 scancode = inb(0x60);
    if (!(scancode & 0x80) && scancode < sizeof(scancode_map)) {
        char c = scancode_map[scancode];
        if (c) push_char(c);
    }
    outb(0x20, 0x20);
}

void keyboard_init(void) {
    head = 0;
    tail = 0;
    irq_install_handler(1, keyboard_callback);
}

int keyboard_getline(char *buffer, int max_len) {
    int len = 0;
    for (;;) {
        int c = serial_read();
        if (c < 0) c = pop_char();
        if (c < 0) {
            halt_cpu();
            continue;
        }
        if (c == '\r') c = '\n';
        if (c == '\n') {
            buffer[len] = 0;
            console_putc('\n');
            return len;
        }
        if (c == '\b' || c == 127) {
            if (len > 0) {
                len--;
                console_putc('\b');
            }
            continue;
        }
        if (c >= 32 && c < 127 && len < max_len - 1) {
            buffer[len++] = (char)c;
            console_putc((char)c);
        }
    }
}
