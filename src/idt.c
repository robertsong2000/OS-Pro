#include "idt.h"
#include "console.h"
#include "io.h"
#include "lib.h"

typedef struct {
    u16 base_low;
    u16 selector;
    u8 zero;
    u8 flags;
    u16 base_high;
} __attribute__((packed)) idt_entry_t;

typedef struct {
    u16 limit;
    u32 base;
} __attribute__((packed)) idt_ptr_t;

extern void idt_flush(u32);

#define ISR_EXTERN(n) extern void isr##n(void);
#define IRQ_EXTERN(n) extern void irq##n(void);

ISR_EXTERN(0) ISR_EXTERN(1) ISR_EXTERN(2) ISR_EXTERN(3)
ISR_EXTERN(4) ISR_EXTERN(5) ISR_EXTERN(6) ISR_EXTERN(7)
ISR_EXTERN(8) ISR_EXTERN(9) ISR_EXTERN(10) ISR_EXTERN(11)
ISR_EXTERN(12) ISR_EXTERN(13) ISR_EXTERN(14) ISR_EXTERN(15)
ISR_EXTERN(16) ISR_EXTERN(17) ISR_EXTERN(18) ISR_EXTERN(19)
ISR_EXTERN(20) ISR_EXTERN(21) ISR_EXTERN(22) ISR_EXTERN(23)
ISR_EXTERN(24) ISR_EXTERN(25) ISR_EXTERN(26) ISR_EXTERN(27)
ISR_EXTERN(28) ISR_EXTERN(29) ISR_EXTERN(30) ISR_EXTERN(31)
IRQ_EXTERN(0) IRQ_EXTERN(1) IRQ_EXTERN(2) IRQ_EXTERN(3)
IRQ_EXTERN(4) IRQ_EXTERN(5) IRQ_EXTERN(6) IRQ_EXTERN(7)
IRQ_EXTERN(8) IRQ_EXTERN(9) IRQ_EXTERN(10) IRQ_EXTERN(11)
IRQ_EXTERN(12) IRQ_EXTERN(13) IRQ_EXTERN(14) IRQ_EXTERN(15)
extern void isr128(void);

static idt_entry_t idt[256];
static idt_ptr_t idtp;
static isr_handler_t handlers[256];

static const char *exception_messages[] = {
    "division by zero", "debug", "nmi", "breakpoint", "overflow", "bounds",
    "invalid opcode", "device unavailable", "double fault", "coprocessor",
    "invalid tss", "segment not present", "stack fault", "general protection",
    "page fault", "reserved", "x87 fault", "alignment", "machine check",
    "simd fault", "virtualization", "control protection"
};

static void idt_set_gate(u8 num, u32 base, u16 selector, u8 flags) {
    idt[num].base_low = base & 0xFFFF;
    idt[num].base_high = (base >> 16) & 0xFFFF;
    idt[num].selector = selector;
    idt[num].zero = 0;
    idt[num].flags = flags;
}

void idt_set_user_gate(u8 n) {
    if (n == 0x80) idt_set_gate(n, (u32)isr128, 0x08, 0xEE);
    idt[n].flags = 0xEE;
}

void isr_install_handler(u8 n, isr_handler_t handler) {
    handlers[n] = handler;
}

void isr_dispatch(registers_t *regs) {
    if (handlers[regs->int_no]) {
        handlers[regs->int_no](regs);
        return;
    }
    if (regs->int_no < 32) {
        console_write("\nEXCEPTION ");
        console_write_dec(regs->int_no);
        console_write(": ");
        if (regs->int_no < 22) console_write(exception_messages[regs->int_no]);
        else console_write("reserved");
        console_write(" eip=");
        console_write_hex(regs->eip);
        console_putc('\n');
        for (;;) halt_cpu();
    }
}

void idt_init(void) {
    idtp.limit = sizeof(idt_entry_t) * 256 - 1;
    idtp.base = (u32)&idt;
    memset(&idt, 0, sizeof(idt));
    memset(&handlers, 0, sizeof(handlers));

    void (*isrs[32])(void) = {
        isr0, isr1, isr2, isr3, isr4, isr5, isr6, isr7,
        isr8, isr9, isr10, isr11, isr12, isr13, isr14, isr15,
        isr16, isr17, isr18, isr19, isr20, isr21, isr22, isr23,
        isr24, isr25, isr26, isr27, isr28, isr29, isr30, isr31
    };
    void (*irqs[16])(void) = {
        irq0, irq1, irq2, irq3, irq4, irq5, irq6, irq7,
        irq8, irq9, irq10, irq11, irq12, irq13, irq14, irq15
    };
    for (int i = 0; i < 32; i++) idt_set_gate((u8)i, (u32)isrs[i], 0x08, 0x8E);
    for (int i = 0; i < 16; i++) idt_set_gate((u8)(32 + i), (u32)irqs[i], 0x08, 0x8E);
    idt_flush((u32)&idtp);
}

void irq_init(void) {
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    outb(0x21, 0x20);
    outb(0xA1, 0x28);
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
    outb(0x21, 0x01);
    outb(0xA1, 0x01);
    outb(0x21, 0x00);
    outb(0xA1, 0x00);
}

void irq_install_handler(u8 irq, isr_handler_t handler) {
    handlers[32 + irq] = handler;
}

void irq_uninstall_handler(u8 irq) {
    handlers[32 + irq] = NULL;
}
