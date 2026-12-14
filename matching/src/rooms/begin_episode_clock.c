#include "room_script.h"

extern u8 D_800948E0[8];
extern u8 D_800948D8[8];
extern u32 D_800BBA68;

u64 read_system_time(void);
u64 unsigned_long_quotient(u64 numerator, u64 denominator);

void begin_episode_clock(void)
{
    D_800BBA68 = unsigned_long_quotient(read_system_time(), 46875000);
    heap_fill(D_800948E0, sizeof(D_800948E0), 0);
    heap_fill(D_800948D8, sizeof(D_800948D8), 0);
}
