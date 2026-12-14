#include "common.h"
#include "sdk/audio.h"

void stop_audio_mixer(void)
{
    if (D_80090660 != NULL) {
        clear_mixer_players();
        D_80090660 = NULL;
        AUDIO_MIXER = NULL;
    }
}
