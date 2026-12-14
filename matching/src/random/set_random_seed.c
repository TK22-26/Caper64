#include "common.h"

extern u32 D_800900B0;

void set_random_seed(u32 seed)
{
    D_800900B0 = seed;
}
