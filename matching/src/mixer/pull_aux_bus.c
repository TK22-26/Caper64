#include "sequence/worker.h"

AudioCommand *pull_aux_bus(s32 offset, AudioCommand *commands)
{
    struct MixerAux *bus = AUDIO_MIXER->aux;
    PhysicalVoice **first = bus->sources;
    PhysicalVoice **sources;
    AudioCommand *clear;
    s32 i;

    /* Clear both channels of the auxiliary sample buffer in DMEM. */
    clear = commands++;
    clear->op = (2u << 24) | 0x7C0;
    clear->argument = 2 * FRAME_SAMPLES * sizeof(s16);
    for (i = 0, sources = first; i < bus->count; i++) {
        commands = render_voice_updates(sources[i], offset, commands);
    }
    return commands;
}
