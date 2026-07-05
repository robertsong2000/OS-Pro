#include "console.h"
#include "block.h"
#include "fs.h"
#include "idt.h"
#include "io.h"
#include "keyboard.h"
#include "memory.h"
#include "process.h"
#include "shell.h"
#include "syscall.h"
#include "timer.h"
#include "userland.h"

void kernel_main(u32 multiboot_magic, u32 multiboot_info) {
    (void)multiboot_magic;
    (void)multiboot_info;

    disable_interrupts();
    console_init();
    console_writeln("os_proto kernel starting");

    gdt_init();
    idt_init();
    irq_init();
    syscall_init();
    memory_init();
    block_init();
    process_init();
    fs_init();
    fs_sync();
    userland_init();
    timer_init(100);
    keyboard_init();
    enable_interrupts();

    console_writeln("subsystems: gdt tss idt syscall pic pit keyboard paging heap block fs process elf userland shell");
    shell_init();
    shell_run();
}
