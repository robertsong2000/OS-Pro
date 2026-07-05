#ifndef OS_FS_H
#define OS_FS_H

#include "types.h"

void fs_init(void);
void fs_list(void);
void fs_list_at(int cwd, const char *path);
int fs_create(const char *name);
int fs_create_at(int cwd, const char *path);
int fs_write(const char *name, const char *data);
int fs_write_at(int cwd, const char *path, const char *data);
const char *fs_read(const char *name);
const char *fs_read_at(int cwd, const char *path);
int fs_mkdir_at(int cwd, const char *path);
int fs_remove_at(int cwd, const char *path);
int fs_copy_at(int cwd, const char *src, const char *dst);
int fs_stat_at(int cwd, const char *path);
void fs_tree_at(int cwd, const char *path);
int fs_chdir(int cwd, const char *path);
void fs_pwd(int cwd, char *out, u32 out_len);
int fs_root(void);
int fs_sync(void);
void fs_status(void);

#endif
