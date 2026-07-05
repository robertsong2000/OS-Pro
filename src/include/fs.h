#ifndef OS_FS_H
#define OS_FS_H

#include "types.h"

void fs_init(void);
void fs_list(void);
int fs_create(const char *name);
int fs_write(const char *name, const char *data);
const char *fs_read(const char *name);
int fs_sync(void);
void fs_status(void);

#endif
