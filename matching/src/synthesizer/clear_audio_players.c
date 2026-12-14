#include "common.h"
#include "sdk/audio.h"

void clear_audio_players(AudioSynth *synth)
{
    synth->players = NULL;
}
