#ifndef OS_SYSCALL_H
#define OS_SYSCALL_H

#include "idt.h"
#include "types.h"

enum {
    SYS_WRITE = 1,
    SYS_EXIT = 2,
    SYS_GETPID = 3,
    SYS_YIELD = 4
};

void syscall_init(void);
u32 syscall_invoke(u32 num, u32 arg1, u32 arg2, u32 arg3);
u32 syscall_count(void);

#endif
