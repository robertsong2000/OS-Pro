#include "fs.h"
#include "block.h"
#include "console.h"
#include "lib.h"

#define MAX_FILES 32
#define NAME_LEN 32
#define DATA_LEN 512

typedef struct {
    bool used;
    char name[NAME_LEN];
    char data[DATA_LEN];
    u32 size;
} file_t;

static file_t files[MAX_FILES];
static bool dirty;

static int find_file(const char *name) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].used && strcmp(files[i].name, name) == 0) return i;
    }
    return -1;
}

static int free_slot(void) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (!files[i].used) return i;
    }
    return -1;
}

void fs_init(void) {
    memset(files, 0, sizeof(files));
    fs_create("welcome.txt");
    fs_write("welcome.txt", "Welcome to os_proto. Try: help, ls, ps, mem, ticks.");
    fs_create("notes.txt");
    fs_write("notes.txt", "This RAM filesystem supports create, overwrite, list, and read.");
}

void fs_list(void) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].used) {
            console_write(files[i].name);
            console_write("  ");
            console_write_dec(files[i].size);
            console_writeln(" bytes");
        }
    }
}

int fs_create(const char *name) {
    if (!name || !*name || strlen(name) >= NAME_LEN) return -1;
    if (find_file(name) >= 0) return 0;
    int slot = free_slot();
    if (slot < 0) return -2;
    files[slot].used = true;
    strncpy(files[slot].name, name, NAME_LEN - 1);
    files[slot].data[0] = 0;
    files[slot].size = 0;
    dirty = true;
    return 0;
}

int fs_write(const char *name, const char *data) {
    int idx = find_file(name);
    if (idx < 0) {
        int rc = fs_create(name);
        if (rc != 0) return rc;
        idx = find_file(name);
    }
    size_t len = strlen(data);
    if (len >= DATA_LEN) len = DATA_LEN - 1;
    strncpy(files[idx].data, data, len);
    files[idx].data[len] = 0;
    files[idx].size = (u32)len;
    dirty = true;
    return 0;
}

const char *fs_read(const char *name) {
    int idx = find_file(name);
    if (idx < 0) return NULL;
    return files[idx].data;
}

int fs_sync(void) {
    u8 sector[512];
    memset(sector, 0, sizeof(sector));
    memcpy(sector, "OSFS", 4);
    u32 used = 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].used) used++;
    }
    memcpy(sector + 4, &used, sizeof(used));
    int rc = block_write(0, sector);
    if (rc == 0) dirty = false;
    return rc;
}

void fs_status(void) {
    u8 sector[512];
    block_read(0, sector);
    console_write("fs: backend=ram-block magic=");
    for (int i = 0; i < 4; i++) console_putc((char)sector[i]);
    console_write(" dirty=");
    console_write(dirty ? "yes" : "no");
    console_write(" block_reads=");
    console_write_dec(block_reads());
    console_write(" block_writes=");
    console_write_dec(block_writes());
    console_putc('\n');
}
