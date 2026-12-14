#include "common.h"
#include "sdk/audio.h"

void stop_audio_mixer(void)
{
    if (gActiveMixer != NULL) {
        clear_mixer_players();
        gActiveMixer = NULL;
        gAudioMixer = NULL;
    }
}
