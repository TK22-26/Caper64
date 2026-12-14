#include "common.h"
#include "sdk/filters.h"

void create_main_filter(AudioBus *bus, AudioFilter **sources, s32 capacity)
{
    initialize_signal_filter(&bus->base, audio_aux_bus_pull, connect_main_source, 7);
    bus->count = 0;
    bus->capacity = capacity;
    bus->sources = sources;
}
