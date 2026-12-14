#include "sequence/bank.h"

SoundBank *select_primary_bank(SoundBank *bank)
{
    if (bank && bank->state < 0) {
        gPrimarySoundBank = bank;
    }
    return gPrimarySoundBank;
}
