#include "sequence/mixer.h"

void bind_audio_table(AudioConfig *config)
{
    config->effect = 6;
    config->parameters = gInitialDelayParameters;
}
