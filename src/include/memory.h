#ifndef OS_MEMORY_H
#define OS_MEMORY_H

#include "types.h"

void memory_init(void);
void *kmalloc(size_t size);
u32 memory_heap_used(void);
u32 memory_heap_free(void);

#endif
