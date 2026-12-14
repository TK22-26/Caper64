#include "common.h"
#include "sdk/audio.h"

void start_audio_mixer(AudioMixer *mixer, AudioConfig *config)
{
    if (D_80090660 == NULL) {
        D_80090660 = mixer;
        if (AUDIO_MIXER == NULL) {
            AUDIO_MIXER = mixer;
            create_mixer_driver(config);
        }
    }
}
