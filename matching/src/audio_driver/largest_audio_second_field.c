#include "sequence/mixer.h"

s32 largest_audio_second_field(void)
{
    s32 index;
    s32 largest = 0;

    for (index = 0; gDelayPresets[index]; index++) {
        if (largest < gDelayPresets[index]->length) {
            largest = gDelayPresets[index]->length;
        }
    }
    return largest;
}
