#include "block.h"
#include "lib.h"

#define SECTOR_SIZE 512
#define SECTORS 128

static u8 ramdisk[SECTORS][SECTOR_SIZE];
static u32 read_count;
static u32 write_count;

void block_init(void) {
    memset(ramdisk, 0, sizeof(ramdisk));
    read_count = 0;
    write_count = 0;
}

int block_read(u32 lba, void *buffer) {
    if (lba >= SECTORS || !buffer) return -1;
    memcpy(buffer, ramdisk[lba], SECTOR_SIZE);
    read_count++;
    return 0;
}

int block_write(u32 lba, const void *buffer) {
    if (lba >= SECTORS || !buffer) return -1;
    memcpy(ramdisk[lba], buffer, SECTOR_SIZE);
    write_count++;
    return 0;
}

u32 block_reads(void) {
    return read_count;
}

u32 block_writes(void) {
    return write_count;
}

u32 block_sector_count(void) {
    return SECTORS;
}
