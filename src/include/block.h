#ifndef OS_BLOCK_H
#define OS_BLOCK_H

#include "types.h"

void block_init(void);
int block_read(u32 lba, void *buffer);
int block_write(u32 lba, const void *buffer);
u32 block_reads(void);
u32 block_writes(void);
u32 block_sector_count(void);

#endif
