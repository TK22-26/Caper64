#include "sequence/bank.h"

void init_sound_bank(SoundBank *bank, void *samples)
{
    relocate_sample_bank(bank, samples);
    if (!gSecondarySoundBank) {
        gSecondarySoundBank = bank;
    }
}
