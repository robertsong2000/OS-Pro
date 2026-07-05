#include "memory.h"
#include "console.h"

#define PAGE_SIZE 4096
#define HEAP_START 0x01000000
#define HEAP_SIZE  (1024 * 1024)

static u32 page_directory[1024] __attribute__((aligned(PAGE_SIZE)));
static u32 first_tables[4][1024] __attribute__((aligned(PAGE_SIZE)));
static u32 heap_cursor = HEAP_START;

static void enable_paging(u32 *directory) {
    __asm__ volatile("mov %0, %%cr3" : : "r"(directory));
    u32 cr0;
    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000;
    __asm__ volatile("mov %0, %%cr0" : : "r"(cr0));
}

void memory_init(void) {
    for (u32 i = 0; i < 1024; i++) page_directory[i] = 0x00000002;
    for (u32 t = 0; t < 4; t++) {
        for (u32 i = 0; i < 1024; i++) {
            u32 addr = (t * 1024 + i) * PAGE_SIZE;
            first_tables[t][i] = addr | 3;
        }
        page_directory[t] = ((u32)first_tables[t]) | 3;
    }
    enable_paging(page_directory);
}

void *kmalloc(size_t size) {
    if (size == 0) return NULL;
    size = (size + 7) & ~7U;
    if (heap_cursor + size > HEAP_START + HEAP_SIZE) return NULL;
    void *ptr = (void *)heap_cursor;
    heap_cursor += size;
    return ptr;
}

u32 memory_heap_used(void) {
    return heap_cursor - HEAP_START;
}

u32 memory_heap_free(void) {
    return HEAP_SIZE - memory_heap_used();
}
