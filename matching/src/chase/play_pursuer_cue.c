#include "riders.h"

void play_pursuer_cue(RoomActor *actor, u16 cue)
{
    Pursuer *self = (Pursuer *)actor;

    if (cue & 0x8000) {
        cue = (cue & 0x7FFF) + self->state.cueBase;
    }
    play_sound_effect(actor, cue, 0, 0x1000);
}
