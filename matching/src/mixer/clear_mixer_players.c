#include "common.h"
#include "sdk/audio.h"

void clear_mixer_players(void)
{
    gAudioMixer->players = NULL;
}
