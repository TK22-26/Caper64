#include "sequence/mixer.h"

void initialize_effect_engine(AudioMixer *mixer, AudioConfig *config)
{
    if (!D_80090660) {
        D_80090660 = mixer;
        if (!AUDIO_MIXER) {
            bind_audio_table(config);
            D_800C0BA8 = D_80090660;
            AUDIO_MIXER = D_80090660;
            initialize_mixer_channels(config);
        }
    }
}
