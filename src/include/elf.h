#ifndef OS_ELF_H
#define OS_ELF_H

#include "types.h"

typedef struct {
    u32 entry;
    u32 memsz;
    u32 filesz;
    u32 valid;
} elf_info_t;

int elf_inspect(const u8 *image, u32 size, elf_info_t *out);

#endif
