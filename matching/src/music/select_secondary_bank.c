#include "sequence/bank.h"

void select_secondary_bank(SoundBank *bank)
{
    if (bank && bank->state < 0) {
        D_800B068C = bank;
    }
}
