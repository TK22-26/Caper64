#include "common.h"

extern u32 gRandomState;

void set_random_seed(u32 seed)
{
    gRandomState = seed;
}
