#include "sequence/mixer.h"

s32 largest_audio_first_field(void)
{
    s32 index;
    s32 largest = 0;

    for (index = 0; gDelayPresets[index]; index++) {
        if (largest < gDelayPresets[index]->sections) {
            largest = gDelayPresets[index]->sections;
        }
    }
    return largest;
}
