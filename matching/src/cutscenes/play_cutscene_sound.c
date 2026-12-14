#include "room_cinema.h"
#include "sound_source.h"

void play_cutscene_sound(CutsceneActor *actor, u16 effect)
{
    s32 pitch = 4096;

    if (effect & 0x8000) {
        effect = (effect & 0x7FFF) + actor->state.soundBank;
        pitch = actor->state.pitch;
    }
    actor->state.soundHandle = play_sound_effect(actor, effect, 0, pitch);
}
