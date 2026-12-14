#include "sequence/bank.h"

void set_audio_worker(void *worker)
{
    D_800B0700 = worker;
}
