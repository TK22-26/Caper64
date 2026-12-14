#include "sequence/bank.h"

extern void relocate_sample_bank(SoundBank *bank, void *samples);

void init_sound_bank(SoundBank *bank, void *samples)
{
    relocate_sample_bank(bank, samples);
    if (!D_800B068C) {
        D_800B068C = bank;
    }
}
