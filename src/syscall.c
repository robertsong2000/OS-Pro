#include "syscall.h"
#include "console.h"
#include "process.h"

static volatile u32 calls;

static void syscall_handler(registers_t *regs) {
    calls++;
    switch (regs->eax) {
        case SYS_WRITE:
            if (regs->ebx) {
                console_write("[user] ");
                console_writeln((const char *)regs->ebx);
                regs->eax = 0;
            } else {
                regs->eax = (u32)-1;
            }
            break;
        case SYS_EXIT:
            process_exit_current((int)regs->ebx);
            regs->eax = 0;
            break;
        case SYS_GETPID:
            regs->eax = process_current_pid();
            break;
        case SYS_YIELD:
            process_request_reschedule();
            regs->eax = 0;
            break;
        default:
            regs->eax = (u32)-38;
            break;
    }
}

void syscall_init(void) {
    calls = 0;
    isr_install_handler(0x80, syscall_handler);
    idt_set_user_gate(0x80);
}

u32 syscall_invoke(u32 num, u32 arg1, u32 arg2, u32 arg3) {
    u32 ret;
    __asm__ volatile(
        "int $0x80"
        : "=a"(ret)
        : "a"(num), "b"(arg1), "c"(arg2), "d"(arg3)
        : "memory");
    return ret;
}

u32 syscall_count(void) {
    return calls;
}
