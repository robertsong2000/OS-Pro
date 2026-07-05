#include "shell.h"
#include "console.h"
#include "block.h"
#include "idt.h"
#include "fs.h"
#include "keyboard.h"
#include "lib.h"
#include "memory.h"
#include "process.h"
#include "syscall.h"
#include "timer.h"
#include "userland.h"
#include "io.h"

static int cwd;

static u32 parse_u32(const char *s) {
    u32 value = 0;
    while (*s >= '0' && *s <= '9') {
        value = value * 10 + (u32)(*s - '0');
        s++;
    }
    return value;
}

static void print_help(void) {
    console_writeln("Commands:");
    console_writeln("  help                 show this help");
    console_writeln("  ls                   list RAM filesystem files");
    console_writeln("  pwd                  print current directory");
    console_writeln("  cd <dir>             change directory");
    console_writeln("  mkdir <dir>          create a directory");
    console_writeln("  rm <path>            remove a file or directory tree");
    console_writeln("  cat <name>           print a file");
    console_writeln("  touch <name>         create an empty file");
    console_writeln("  write <name> <text>  overwrite or create a file");
    console_writeln("  echo <text> [> file] print text or write it to a file");
    console_writeln("  cp <src> <dst>       copy a file");
    console_writeln("  stat <path>          show file or directory metadata");
    console_writeln("  tree [path]          print a directory tree");
    console_writeln("  ps                   list kernel tasks");
    console_writeln("  run <name>           create a demo task");
    console_writeln("  kill <pid>           mark a task zombie");
    console_writeln("  apps                 list built-in ELF user apps");
    console_writeln("  exec <name>          load ELF metadata and run app via syscalls");
    console_writeln("  syscall              invoke int 0x80 smoke path");
    console_writeln("  sched                show preemptive scheduler counters");
    console_writeln("  blk                  show block backend counters");
    console_writeln("  sync                 flush RAM fs metadata to block backend");
    console_writeln("  gdt                  show user segments and TSS state");
    console_writeln("  mem                  show kernel heap counters");
    console_writeln("  ticks                show timer ticks");
    console_writeln("  clear                clear screen");
    console_writeln("  reboot               reboot via keyboard controller");
}

static void command_write(char *cursor) {
    char *name = next_token(&cursor);
    char *data = skip_spaces(cursor);
    if (!name || !*data) {
        console_writeln("usage: write <name> <text>");
        return;
    }
    int rc = fs_write_at(cwd, name, data);
    if (rc == 0) console_writeln("ok");
    else console_writeln("write failed");
}

static void command_echo(char *cursor) {
    char *redir = NULL;
    for (char *p = cursor; *p; p++) {
        if (*p == '>' && (p == cursor || p[-1] == ' ') && (p[1] == ' ' || p[1] == 0)) {
            *p = 0;
            redir = p + 1;
            break;
        }
    }
    char *text = skip_spaces(cursor);
    if (redir) {
        char *end = text + strlen(text);
        while (end > text && (end[-1] == ' ' || end[-1] == '\t')) {
            *--end = 0;
        }
    }
    if (redir) {
        char *path = skip_spaces(redir);
        if (!*path) {
            console_writeln("usage: echo <text> > <file>");
            return;
        }
        int rc = fs_write_at(cwd, path, text);
        if (rc == 0) console_writeln("ok");
        else console_writeln("echo write failed");
    } else {
        console_writeln(text);
    }
}

static void dispatch(char *line) {
    char *cursor = line;
    char *cmd = next_token(&cursor);
    if (!cmd) return;

    if (strcmp(cmd, "help") == 0) {
        print_help();
    } else if (strcmp(cmd, "ls") == 0) {
        char *path = next_token(&cursor);
        fs_list_at(cwd, path);
    } else if (strcmp(cmd, "pwd") == 0) {
        char path[128];
        fs_pwd(cwd, path, sizeof(path));
        console_writeln(path);
    } else if (strcmp(cmd, "cd") == 0) {
        char *path = next_token(&cursor);
        if (!path) {
            console_writeln("usage: cd <dir>");
            return;
        }
        int next = fs_chdir(cwd, path);
        if (next >= 0) cwd = next;
        else console_writeln("directory not found");
    } else if (strcmp(cmd, "mkdir") == 0) {
        char *path = next_token(&cursor);
        if (!path) {
            console_writeln("usage: mkdir <dir>");
            return;
        }
        int rc = fs_mkdir_at(cwd, path);
        if (rc == 0) console_writeln("ok");
        else console_writeln("mkdir failed");
    } else if (strcmp(cmd, "rm") == 0) {
        char *path = next_token(&cursor);
        if (!path) {
            console_writeln("usage: rm <path>");
            return;
        }
        int rc = fs_remove_at(cwd, path);
        if (rc == 0) console_writeln("ok");
        else console_writeln("rm failed");
    } else if (strcmp(cmd, "cat") == 0) {
        char *name = next_token(&cursor);
        if (!name) {
            console_writeln("usage: cat <name>");
            return;
        }
        const char *data = fs_read_at(cwd, name);
        if (data) console_writeln(data);
        else console_writeln("file not found");
    } else if (strcmp(cmd, "touch") == 0) {
        char *name = next_token(&cursor);
        if (!name) {
            console_writeln("usage: touch <name>");
            return;
        }
        int rc = fs_create_at(cwd, name);
        if (rc == 0) console_writeln("ok");
        else console_writeln("touch failed");
    } else if (strcmp(cmd, "write") == 0) {
        command_write(cursor);
    } else if (strcmp(cmd, "echo") == 0) {
        command_echo(cursor);
    } else if (strcmp(cmd, "cp") == 0) {
        char *src = next_token(&cursor);
        char *dst = next_token(&cursor);
        if (!src || !dst) {
            console_writeln("usage: cp <src> <dst>");
            return;
        }
        int rc = fs_copy_at(cwd, src, dst);
        if (rc == 0) console_writeln("ok");
        else console_writeln("cp failed");
    } else if (strcmp(cmd, "stat") == 0) {
        char *path = next_token(&cursor);
        if (!path) path = ".";
        if (fs_stat_at(cwd, path) != 0) console_writeln("stat failed");
    } else if (strcmp(cmd, "tree") == 0) {
        char *path = next_token(&cursor);
        fs_tree_at(cwd, path);
    } else if (strcmp(cmd, "ps") == 0) {
        process_list();
    } else if (strcmp(cmd, "run") == 0) {
        char *name = next_token(&cursor);
        int pid = process_spawn(name ? name : "task");
        if (pid > 0) {
            console_write("spawned pid ");
            console_write_dec((u32)pid);
            console_putc('\n');
        } else {
            console_writeln("process table full");
        }
    } else if (strcmp(cmd, "kill") == 0) {
        char *pid_s = next_token(&cursor);
        if (!pid_s) {
            console_writeln("usage: kill <pid>");
            return;
        }
        if (process_kill(parse_u32(pid_s)) == 0) console_writeln("ok");
        else console_writeln("pid not found");
    } else if (strcmp(cmd, "apps") == 0) {
        userland_list();
    } else if (strcmp(cmd, "exec") == 0) {
        char *name = next_token(&cursor);
        if (!name) {
            console_writeln("usage: exec <name>");
            return;
        }
        int pid = userland_exec(name);
        if (pid > 0) {
            console_write("exec pid ");
            console_write_dec((u32)pid);
            console_writeln(" exited");
        } else {
            console_writeln("exec failed");
        }
    } else if (strcmp(cmd, "syscall") == 0) {
        u32 before = syscall_count();
        u32 pid = syscall_invoke(SYS_GETPID, 0, 0, 0);
        syscall_invoke(SYS_WRITE, (u32)"direct int80 syscall smoke", 0, 0);
        console_write("syscall: int80=yes pid=");
        console_write_dec(pid);
        console_write(" calls_delta=");
        console_write_dec(syscall_count() - before);
        console_putc('\n');
    } else if (strcmp(cmd, "sched") == 0) {
        process_sched_status();
    } else if (strcmp(cmd, "blk") == 0) {
        console_write("block: sectors=");
        console_write_dec(block_sector_count());
        console_write(" reads=");
        console_write_dec(block_reads());
        console_write(" writes=");
        console_write_dec(block_writes());
        console_putc('\n');
        fs_status();
    } else if (strcmp(cmd, "sync") == 0) {
        if (fs_sync() == 0) console_writeln("sync ok");
        else console_writeln("sync failed");
    } else if (strcmp(cmd, "gdt") == 0) {
        gdt_print_status();
    } else if (strcmp(cmd, "mem") == 0) {
        console_write("heap used=");
        console_write_dec(memory_heap_used());
        console_write(" free=");
        console_write_dec(memory_heap_free());
        console_putc('\n');
    } else if (strcmp(cmd, "ticks") == 0) {
        console_write("ticks=");
        console_write_dec(timer_ticks());
        console_putc('\n');
    } else if (strcmp(cmd, "clear") == 0) {
        console_clear();
    } else if (strcmp(cmd, "reboot") == 0) {
        console_writeln("rebooting");
        while (inb(0x64) & 0x02) {}
        outb(0x64, 0xFE);
    } else {
        console_write("unknown command: ");
        console_writeln(cmd);
    }
}

void shell_init(void) {
    cwd = fs_root();
    console_writeln("Type 'help' for commands.");
}

void shell_run(void) {
    char line[160];
    char path[128];
    for (;;) {
        fs_pwd(cwd, path, sizeof(path));
        console_write("os:");
        console_write(path);
        console_write("> ");
        keyboard_getline(line, sizeof(line));
        dispatch(line);
    }
}
