#include "sequence/mixer.h"

void initialize_effect_engine(AudioMixer *mixer, AudioConfig *config)
{
    if (!gActiveMixer) {
        gActiveMixer = mixer;
        if (!gAudioMixer) {
            bind_audio_table(config);
            gEffectMixer = gActiveMixer;
            gAudioMixer = gActiveMixer;
            initialize_mixer_channels(config);
        }
    }
}
