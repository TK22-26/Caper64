#include "sequence/mixer.h"

s32 largest_audio_first_field(void)
{
    s32 index;
    s32 largest = 0;

    for (index = 0; D_80090374[index]; index++) {
        if (largest < D_80090374[index]->sections) {
            largest = D_80090374[index]->sections;
        }
    }
    return largest;
}
