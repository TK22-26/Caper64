#include "riders.h"

void stop_rider_sound(Rider *rider)
{
    if (rider->state.sound) {
        release_sound_source(rider->state.sound);
    }
}
