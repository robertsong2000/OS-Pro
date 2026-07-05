#ifndef OS_TIMER_H
#define OS_TIMER_H

#include "types.h"

void timer_init(u32 frequency);
u32 timer_ticks(void);

#endif
