#include "elf.h"
#include "lib.h"

#define EI_NIDENT 16
#define PT_LOAD 1

typedef struct {
    u8 ident[EI_NIDENT];
    u16 type;
    u16 machine;
    u32 version;
    u32 entry;
    u32 phoff;
    u32 shoff;
    u32 flags;
    u16 ehsize;
    u16 phentsize;
    u16 phnum;
    u16 shentsize;
    u16 shnum;
    u16 shstrndx;
} __attribute__((packed)) elf32_ehdr_t;

typedef struct {
    u32 type;
    u32 offset;
    u32 vaddr;
    u32 paddr;
    u32 filesz;
    u32 memsz;
    u32 flags;
    u32 align;
} __attribute__((packed)) elf32_phdr_t;

int elf_inspect(const u8 *image, u32 size, elf_info_t *out) {
    if (!image || !out || size < sizeof(elf32_ehdr_t)) return -1;
    const elf32_ehdr_t *eh = (const elf32_ehdr_t *)image;
    if (eh->ident[0] != 0x7F || eh->ident[1] != 'E' || eh->ident[2] != 'L' || eh->ident[3] != 'F') return -2;
    if (eh->ident[4] != 1 || eh->machine != 3 || eh->phentsize != sizeof(elf32_phdr_t)) return -3;
    if (eh->phoff + (u32)eh->phnum * sizeof(elf32_phdr_t) > size) return -4;

    memset(out, 0, sizeof(*out));
    out->entry = eh->entry;
    for (u16 i = 0; i < eh->phnum; i++) {
        const elf32_phdr_t *ph = (const elf32_phdr_t *)(image + eh->phoff + (u32)i * sizeof(elf32_phdr_t));
        if (ph->type == PT_LOAD) {
            if (ph->offset + ph->filesz > size) return -5;
            out->filesz += ph->filesz;
            out->memsz += ph->memsz;
            out->valid = 1;
        }
    }
    return out->valid ? 0 : -6;
}
