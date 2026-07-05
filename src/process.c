#include "process.h"
#include "console.h"
#include "lib.h"

#define MAX_PROCS 16

typedef enum {
    PROC_EMPTY,
    PROC_RUNNABLE,
    PROC_SLEEPING,
    PROC_ZOMBIE
} proc_state_t;

typedef struct {
    u32 pid;
    proc_state_t state;
    bool user;
    char name[24];
    u32 runtime;
    u32 counter;
    u32 entry;
    u32 memsz;
    int exit_code;
} proc_t;

static proc_t procs[MAX_PROCS];
static u32 next_pid = 1;
static u32 current_pid;
static u32 preemptions;
static volatile bool reschedule_pending;

static const char *state_name(proc_state_t state) {
    switch (state) {
        case PROC_RUNNABLE: return "run";
        case PROC_SLEEPING: return "sleep";
        case PROC_ZOMBIE: return "zombie";
        default: return "empty";
    }
}

void process_init(void) {
    memset(procs, 0, sizeof(procs));
    process_spawn("idle");
    process_spawn("init");
}

int process_spawn(const char *name) {
    for (int i = 0; i < MAX_PROCS; i++) {
        if (procs[i].state == PROC_EMPTY || procs[i].state == PROC_ZOMBIE) {
            procs[i].pid = next_pid++;
            procs[i].state = PROC_RUNNABLE;
            procs[i].user = false;
            procs[i].runtime = 0;
            procs[i].counter = 0;
            procs[i].entry = 0;
            procs[i].memsz = 0;
            procs[i].exit_code = 0;
            strncpy(procs[i].name, name && *name ? name : "task", sizeof(procs[i].name) - 1);
            procs[i].name[sizeof(procs[i].name) - 1] = 0;
            return (int)procs[i].pid;
        }
    }
    return -1;
}

int process_spawn_user(const char *name, u32 entry, u32 memsz) {
    int pid = process_spawn(name);
    if (pid < 0) return pid;
    for (int i = 0; i < MAX_PROCS; i++) {
        if (procs[i].pid == (u32)pid) {
            procs[i].user = true;
            procs[i].entry = entry;
            procs[i].memsz = memsz;
            return pid;
        }
    }
    return -1;
}

int process_kill(u32 pid) {
    for (int i = 0; i < MAX_PROCS; i++) {
        if (procs[i].state != PROC_EMPTY && procs[i].pid == pid) {
            procs[i].state = PROC_ZOMBIE;
            return 0;
        }
    }
    return -1;
}

void process_list(void) {
    console_writeln("PID  MODE  STATE   TICKS  NAME");
    for (int i = 0; i < MAX_PROCS; i++) {
        if (procs[i].state != PROC_EMPTY) {
            console_write_dec(procs[i].pid);
            console_write("    ");
            console_write(procs[i].user ? "user" : "kern");
            console_write("  ");
            console_write(state_name(procs[i].state));
            console_write("     ");
            console_write_dec(procs[i].runtime);
            console_write("      ");
            console_writeln(procs[i].name);
        }
    }
}

void process_tick(void) {
    for (int i = 0; i < MAX_PROCS; i++) {
        if (procs[i].state == PROC_RUNNABLE) {
            procs[i].runtime++;
            procs[i].counter++;
            if (procs[i].counter > 1000000) procs[i].counter = 0;
        }
    }
    preemptions++;
    reschedule_pending = true;
}

void process_request_reschedule(void) {
    reschedule_pending = true;
}

void process_exit_current(int code) {
    for (int i = 0; i < MAX_PROCS; i++) {
        if (procs[i].pid == current_pid) {
            procs[i].state = PROC_ZOMBIE;
            procs[i].exit_code = code;
            return;
        }
    }
}

u32 process_current_pid(void) {
    return current_pid;
}

void process_set_current(u32 pid) {
    current_pid = pid;
}

void process_sched_status(void) {
    console_write("scheduler: preemptive_tick=yes quantum_source=pit pending=");
    console_write(reschedule_pending ? "yes" : "no");
    console_write(" preemptions=");
    console_write_dec(preemptions);
    console_writeln(" context_switch=cooperative-prototype");
    reschedule_pending = false;
}
