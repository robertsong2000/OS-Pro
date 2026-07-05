#include "userland.h"
#include "console.h"
#include "elf.h"
#include "lib.h"
#include "process.h"
#include "syscall.h"

static const u8 hello_elf[] = {
    0x7f, 'E', 'L', 'F', 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    2, 0, 3, 0, 1, 0, 0, 0, 0x00, 0x80, 0x04, 0x08,
    0x34, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x34, 0, 0x20, 0,
    1, 0, 0, 0, 0, 0, 0, 0,
    1, 0, 0, 0, 0x54, 0, 0, 0, 0x00, 0x80, 0x04, 0x08, 0x00, 0x80, 0x04, 0x08,
    4, 0, 0, 0, 4, 0, 0, 0, 5, 0, 0, 0, 0x00, 0x10, 0, 0,
    0x90, 0x90, 0x90, 0x90
};

typedef struct {
    const char *name;
    const u8 *image;
    u32 size;
    const char *message;
} app_t;

static app_t apps[] = {
    {"hello", hello_elf, sizeof(hello_elf), "hello from ELF-backed user app"},
    {"uname", hello_elf, sizeof(hello_elf), "os_proto userland i386"},
};

void userland_init(void) {
}

void userland_list(void) {
    console_writeln("APP    ENTRY       FILESZ  MEMSZ");
    for (u32 i = 0; i < sizeof(apps) / sizeof(apps[0]); i++) {
        elf_info_t info;
        int rc = elf_inspect(apps[i].image, apps[i].size, &info);
        console_write(apps[i].name);
        console_write("   ");
        if (rc == 0) {
            console_write_hex(info.entry);
            console_write("  ");
            console_write_dec(info.filesz);
            console_write("      ");
            console_write_dec(info.memsz);
            console_putc('\n');
        } else {
            console_writeln("invalid");
        }
    }
}

int userland_exec(const char *name) {
    for (u32 i = 0; i < sizeof(apps) / sizeof(apps[0]); i++) {
        if (strcmp(name, apps[i].name) == 0) {
            elf_info_t info;
            int rc = elf_inspect(apps[i].image, apps[i].size, &info);
            if (rc != 0) return rc;
            int pid = process_spawn_user(name, info.entry, info.memsz);
            if (pid < 0) return -10;
            process_set_current((u32)pid);
            syscall_invoke(SYS_WRITE, (u32)apps[i].message, 0, 0);
            syscall_invoke(SYS_EXIT, 0, 0, 0);
            process_set_current(0);
            return pid;
        }
    }
    return -1;
}
