#include "common.h"
#include "sdk/audio.h"

void start_audio_mixer(AudioMixer *mixer, AudioConfig *config)
{
    if (gActiveMixer == NULL) {
        gActiveMixer = mixer;
        if (gAudioMixer == NULL) {
            gAudioMixer = mixer;
            create_mixer_driver(config);
        }
    }
}
