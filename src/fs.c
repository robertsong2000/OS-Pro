#include "fs.h"
#include "block.h"
#include "console.h"
#include "lib.h"

#define MAX_NODES 48
#define NAME_LEN 32
#define DATA_LEN 512
#define PATH_LEN 128

typedef enum {
    NODE_FREE,
    NODE_FILE,
    NODE_DIR
} node_type_t;

typedef struct {
    bool used;
    node_type_t type;
    int parent;
    char name[NAME_LEN];
    char data[DATA_LEN];
    u32 size;
} node_t;

static node_t nodes[MAX_NODES];
static bool dirty;

static int alloc_node(void) {
    for (int i = 0; i < MAX_NODES; i++) {
        if (!nodes[i].used) return i;
    }
    return -1;
}

static int find_child(int parent, const char *name) {
    if (!name || !*name) return -1;
    for (int i = 0; i < MAX_NODES; i++) {
        if (nodes[i].used && nodes[i].parent == parent && strcmp(nodes[i].name, name) == 0) return i;
    }
    return -1;
}

static int create_child(int parent, const char *name, node_type_t type) {
    if (parent < 0 || !nodes[parent].used || nodes[parent].type != NODE_DIR) return -1;
    if (!name || !*name || strlen(name) >= NAME_LEN) return -2;
    if (find_child(parent, name) >= 0) return -3;
    int slot = alloc_node();
    if (slot < 0) return -4;
    nodes[slot].used = true;
    nodes[slot].type = type;
    nodes[slot].parent = parent;
    strncpy(nodes[slot].name, name, NAME_LEN - 1);
    nodes[slot].name[NAME_LEN - 1] = 0;
    nodes[slot].data[0] = 0;
    nodes[slot].size = 0;
    dirty = true;
    return slot;
}

static int path_next(char **cursor, char *component) {
    char *s = *cursor;
    while (*s == '/') s++;
    if (!*s) {
        *cursor = s;
        return 0;
    }
    int len = 0;
    while (*s && *s != '/') {
        if (len < NAME_LEN - 1) component[len++] = *s;
        s++;
    }
    component[len] = 0;
    *cursor = s;
    return 1;
}

static int resolve_path(int cwd, const char *path) {
    if (!path || !*path) return cwd;
    char local[PATH_LEN];
    strncpy(local, path, PATH_LEN - 1);
    local[PATH_LEN - 1] = 0;
    int cur = local[0] == '/' ? 0 : cwd;
    char *cursor = local;
    char part[NAME_LEN];
    while (path_next(&cursor, part)) {
        if (strcmp(part, ".") == 0) continue;
        if (strcmp(part, "..") == 0) {
            if (cur != 0) cur = nodes[cur].parent;
            continue;
        }
        int next = find_child(cur, part);
        if (next < 0) return -1;
        cur = next;
    }
    return cur;
}

static int resolve_parent(int cwd, const char *path, char *leaf) {
    if (!path || !*path) return -1;
    char local[PATH_LEN];
    strncpy(local, path, PATH_LEN - 1);
    local[PATH_LEN - 1] = 0;
    int cur = local[0] == '/' ? 0 : cwd;
    char *cursor = local;
    char part[NAME_LEN];
    char last[NAME_LEN];
    last[0] = 0;
    while (path_next(&cursor, part)) {
        if (!*cursor || (cursor[0] == '/' && cursor[1] == 0)) {
            strncpy(last, part, NAME_LEN - 1);
            last[NAME_LEN - 1] = 0;
            break;
        }
        if (strcmp(part, ".") == 0) continue;
        if (strcmp(part, "..") == 0) {
            if (cur != 0) cur = nodes[cur].parent;
            continue;
        }
        int next = find_child(cur, part);
        if (next < 0 || nodes[next].type != NODE_DIR) return -1;
        cur = next;
    }
    if (!last[0] || strcmp(last, ".") == 0 || strcmp(last, "..") == 0) return -1;
    strncpy(leaf, last, NAME_LEN - 1);
    leaf[NAME_LEN - 1] = 0;
    return cur;
}

static void remove_node_recursive(int idx) {
    for (int i = 0; i < MAX_NODES; i++) {
        if (i != idx && nodes[i].used && nodes[i].parent == idx) remove_node_recursive(i);
    }
    if (idx != 0) {
        nodes[idx].used = false;
        nodes[idx].type = NODE_FREE;
        dirty = true;
    }
}

static void print_indent(int depth) {
    for (int i = 0; i < depth; i++) console_write("  ");
}

static void print_tree(int idx, int depth) {
    print_indent(depth);
    console_write(idx == 0 ? "/" : nodes[idx].name);
    if (nodes[idx].type == NODE_DIR && idx != 0) console_writeln("/");
    else if (nodes[idx].type == NODE_DIR) console_writeln("");
    else {
        console_write("  ");
        console_write_dec(nodes[idx].size);
        console_writeln(" bytes");
    }
    for (int i = 0; i < MAX_NODES; i++) {
        if (i != idx && nodes[i].used && nodes[i].parent == idx) print_tree(i, depth + 1);
    }
}

void fs_init(void) {
    memset(nodes, 0, sizeof(nodes));
    nodes[0].used = true;
    nodes[0].type = NODE_DIR;
    nodes[0].parent = 0;
    strcpy(nodes[0].name, "/");
    fs_mkdir_at(0, "/home");
    fs_mkdir_at(0, "/bin");
    fs_write_at(0, "/welcome.txt", "Welcome to os_proto. Try: help, ls, ps, mem, ticks.");
    fs_write_at(0, "/home/notes.txt", "This directory filesystem supports mkdir, cd, rm, cp, stat, and tree.");
}

int fs_root(void) {
    return 0;
}

void fs_list_at(int cwd, const char *path) {
    int dir = path && *path ? resolve_path(cwd, path) : cwd;
    if (dir < 0) {
        console_writeln("path not found");
        return;
    }
    if (nodes[dir].type == NODE_FILE) {
        console_write(nodes[dir].name);
        console_write("  ");
        console_write_dec(nodes[dir].size);
        console_writeln(" bytes");
        return;
    }
    for (int i = 0; i < MAX_NODES; i++) {
        if (i != dir && nodes[i].used && nodes[i].parent == dir) {
            console_write(nodes[i].name);
            if (nodes[i].type == NODE_DIR) console_write("/");
            console_write("  ");
            if (nodes[i].type == NODE_FILE) {
                console_write_dec(nodes[i].size);
                console_writeln(" bytes");
            } else {
                console_writeln("dir");
            }
        }
    }
}

void fs_list(void) {
    fs_list_at(0, "/");
}

int fs_create_at(int cwd, const char *path) {
    char leaf[NAME_LEN];
    int parent = resolve_parent(cwd, path, leaf);
    if (parent < 0) return -1;
    int existing = find_child(parent, leaf);
    if (existing >= 0) return nodes[existing].type == NODE_FILE ? 0 : -2;
    return create_child(parent, leaf, NODE_FILE) >= 0 ? 0 : -3;
}

int fs_create(const char *name) {
    return fs_create_at(0, name);
}

int fs_write_at(int cwd, const char *path, const char *data) {
    char leaf[NAME_LEN];
    int parent = resolve_parent(cwd, path, leaf);
    if (parent < 0) return -1;
    int idx = find_child(parent, leaf);
    if (idx < 0) {
        idx = create_child(parent, leaf, NODE_FILE);
        if (idx < 0) return idx;
    }
    if (nodes[idx].type != NODE_FILE) return -2;
    size_t len = strlen(data);
    if (len >= DATA_LEN) len = DATA_LEN - 1;
    strncpy(nodes[idx].data, data, len);
    nodes[idx].data[len] = 0;
    nodes[idx].size = (u32)len;
    dirty = true;
    return 0;
}

int fs_write(const char *name, const char *data) {
    return fs_write_at(0, name, data);
}

const char *fs_read_at(int cwd, const char *path) {
    int idx = resolve_path(cwd, path);
    if (idx < 0 || nodes[idx].type != NODE_FILE) return NULL;
    return nodes[idx].data;
}

const char *fs_read(const char *name) {
    return fs_read_at(0, name);
}

int fs_mkdir_at(int cwd, const char *path) {
    char leaf[NAME_LEN];
    int parent = resolve_parent(cwd, path, leaf);
    if (parent < 0) return -1;
    int existing = find_child(parent, leaf);
    if (existing >= 0) return nodes[existing].type == NODE_DIR ? 0 : -2;
    return create_child(parent, leaf, NODE_DIR) >= 0 ? 0 : -3;
}

int fs_remove_at(int cwd, const char *path) {
    int idx = resolve_path(cwd, path);
    if (idx <= 0) return -1;
    remove_node_recursive(idx);
    return 0;
}

int fs_copy_at(int cwd, const char *src, const char *dst) {
    const char *data = fs_read_at(cwd, src);
    if (!data) return -1;
    return fs_write_at(cwd, dst, data);
}

int fs_stat_at(int cwd, const char *path) {
    int idx = resolve_path(cwd, path);
    if (idx < 0) return -1;
    console_write(nodes[idx].type == NODE_DIR ? "dir " : "file ");
    console_write(path && *path ? path : ".");
    console_write(" size=");
    console_write_dec(nodes[idx].size);
    console_write(" parent=");
    console_write_dec((u32)nodes[idx].parent);
    console_putc('\n');
    return 0;
}

void fs_tree_at(int cwd, const char *path) {
    int idx = path && *path ? resolve_path(cwd, path) : cwd;
    if (idx < 0) {
        console_writeln("path not found");
        return;
    }
    print_tree(idx, 0);
}

int fs_chdir(int cwd, const char *path) {
    int idx = resolve_path(cwd, path);
    if (idx < 0 || nodes[idx].type != NODE_DIR) return -1;
    return idx;
}

void fs_pwd(int cwd, char *out, u32 out_len) {
    if (!out || out_len == 0) return;
    if (cwd == 0) {
        strncpy(out, "/", out_len - 1);
        out[out_len - 1] = 0;
        return;
    }
    char parts[8][NAME_LEN];
    int count = 0;
    int cur = cwd;
    while (cur != 0 && count < 8) {
        strncpy(parts[count++], nodes[cur].name, NAME_LEN - 1);
        cur = nodes[cur].parent;
    }
    out[0] = 0;
    for (int i = count - 1; i >= 0; i--) {
        if (strlen(out) + strlen(parts[i]) + 2 >= out_len) break;
        char *end = out + strlen(out);
        *end++ = '/';
        strcpy(end, parts[i]);
    }
    if (!out[0]) strcpy(out, "/");
}

int fs_sync(void) {
    u8 sector[512];
    memset(sector, 0, sizeof(sector));
    memcpy(sector, "OSFS", 4);
    u32 used = 0;
    for (int i = 0; i < MAX_NODES; i++) {
        if (nodes[i].used) used++;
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
