#include "sequence/bank.h"

void set_sequence_callback(void *callback)
{
    D_800B06A0 = callback;
}
