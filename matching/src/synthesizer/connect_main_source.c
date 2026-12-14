#include "common.h"
#include "sdk/filters.h"

s32 connect_main_source(AudioFilter *filter, s32 parameter, void *value)
{
    AudioBus *bus = (AudioBus *)filter;
    AudioFilter **sources = bus->sources;

    if (parameter == 2) {
        sources[bus->count++] = value;
    }
    return 0;
}
