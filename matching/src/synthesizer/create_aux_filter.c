#include "common.h"
#include "sdk/filters.h"

void create_aux_filter(AudioBus *bus, AudioFilter **sources, s32 capacity)
{
    initialize_signal_filter(&bus->base, pull_audio_bus, connect_aux_source, 6);
    bus->count = 0;
    bus->capacity = capacity;
    bus->sources = sources;
}
