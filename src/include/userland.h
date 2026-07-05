#ifndef OS_USERLAND_H
#define OS_USERLAND_H

void userland_init(void);
void userland_list(void);
int userland_exec(const char *name);

#endif
