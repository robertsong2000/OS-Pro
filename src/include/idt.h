#ifndef OS_IDT_H
#define OS_IDT_H

#include "types.h"

typedef struct registers {
    u32 ds;
    u32 edi, esi, ebp, esp, ebx, edx, ecx, eax;
    u32 int_no, err_code;
    u32 eip, cs, eflags, useresp, ss;
} registers_t;

typedef void (*isr_handler_t)(registers_t *);

void gdt_init(void);
void gdt_set_kernel_stack(u32 stack);
void gdt_print_status(void);
void idt_init(void);
void idt_set_user_gate(u8 n);
void isr_install_handler(u8 n, isr_handler_t handler);
void irq_init(void);
void irq_install_handler(u8 irq, isr_handler_t handler);
void irq_uninstall_handler(u8 irq);

#endif
