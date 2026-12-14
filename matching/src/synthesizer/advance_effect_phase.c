#include "common.h"
#include "sdk/effects.h"

f32 advance_effect_phase(DelayTap *oscillator, s32 samples)
{
    f32 position;

    /* Fold the four-unit phase into a triangle wave in [-1, 1]. */
    oscillator->position += oscillator->increment * samples;
    oscillator->position = oscillator->position > 2.0 ?
        oscillator->position - 4.0 : oscillator->position;
    position = oscillator->position;
    position = position < 0.0f ? -position : position;
    position -= 1.0;
    return oscillator->depth * position;
}
