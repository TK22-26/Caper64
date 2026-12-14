#include "common.h"
#include "sdk/audio.h"

void clear_mixer_players(void)
{
    AUDIO_MIXER->players = NULL;
}
