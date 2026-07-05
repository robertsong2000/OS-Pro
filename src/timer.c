#include "timer.h"
#include "idt.h"
#include "io.h"
#include "process.h"

static volatile u32 ticks;

static void timer_callback(registers_t *regs) {
    (void)regs;
    ticks++;
    process_tick();
    outb(0x20, 0x20);
}

void timer_init(u32 frequency) {
    u32 divisor = 1193180 / frequency;
    irq_install_handler(0, timer_callback);
    outb(0x43, 0x36);
    outb(0x40, (u8)(divisor & 0xFF));
    outb(0x40, (u8)((divisor >> 8) & 0xFF));
}

u32 timer_ticks(void) {
    return ticks;
}
