#include "idt.h"
#include "types.h"

typedef struct {
    u16 limit_low;
    u16 base_low;
    u8 base_middle;
    u8 access;
    u8 granularity;
    u8 base_high;
} __attribute__((packed)) gdt_entry_t;

typedef struct {
    u16 limit;
    u32 base;
} __attribute__((packed)) gdt_ptr_t;

extern void gdt_flush(u32);

typedef struct {
    u32 prev_tss;
    u32 esp0;
    u32 ss0;
    u32 esp1;
    u32 ss1;
    u32 esp2;
    u32 ss2;
    u32 cr3;
    u32 eip;
    u32 eflags;
    u32 eax, ecx, edx, ebx;
    u32 esp, ebp, esi, edi;
    u32 es, cs, ss, ds, fs, gs;
    u32 ldt;
    u16 trap;
    u16 iomap_base;
} __attribute__((packed)) tss_entry_t;

extern void tss_flush(void);

static gdt_entry_t gdt[6];
static gdt_ptr_t gdtp;
static tss_entry_t tss;

static void gdt_set_gate(int num, u32 base, u32 limit, u8 access, u8 gran) {
    gdt[num].base_low = base & 0xFFFF;
    gdt[num].base_middle = (base >> 16) & 0xFF;
    gdt[num].base_high = (base >> 24) & 0xFF;
    gdt[num].limit_low = limit & 0xFFFF;
    gdt[num].granularity = (limit >> 16) & 0x0F;
    gdt[num].granularity |= gran & 0xF0;
    gdt[num].access = access;
}

void gdt_init(void) {
    gdtp.limit = (sizeof(gdt_entry_t) * 6) - 1;
    gdtp.base = (u32)&gdt;
    gdt_set_gate(0, 0, 0, 0, 0);
    gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);
    gdt_set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF);
    gdt_set_gate(3, 0, 0xFFFFFFFF, 0xFA, 0xCF);
    gdt_set_gate(4, 0, 0xFFFFFFFF, 0xF2, 0xCF);
    gdt_set_gate(5, (u32)&tss, sizeof(tss_entry_t), 0x89, 0x40);
    tss.ss0 = 0x10;
    tss.esp0 = 0x90000;
    tss.cs = 0x1B;
    tss.ss = 0x23;
    tss.ds = 0x23;
    tss.es = 0x23;
    tss.fs = 0x23;
    tss.gs = 0x23;
    tss.iomap_base = sizeof(tss_entry_t);
    gdt_flush((u32)&gdtp);
    tss_flush();
}

void gdt_set_kernel_stack(u32 stack) {
    tss.esp0 = stack;
}

void gdt_print_status(void) {
    extern void console_write(const char *);
    extern void console_write_hex(u32);
    extern void console_writeln(const char *);
    console_write("gdt: kernel_cs=0x08 kernel_ds=0x10 user_cs=0x1B user_ds=0x23 tss_esp0=");
    console_write_hex(tss.esp0);
    console_writeln("");
}
