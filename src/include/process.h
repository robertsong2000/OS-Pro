#ifndef OS_PROCESS_H
#define OS_PROCESS_H

#include "types.h"

void process_init(void);
int process_spawn(const char *name);
int process_spawn_user(const char *name, u32 entry, u32 memsz);
int process_kill(u32 pid);
void process_list(void);
void process_tick(void);
void process_request_reschedule(void);
void process_exit_current(int code);
u32 process_current_pid(void);
void process_set_current(u32 pid);
void process_sched_status(void);

#endif
