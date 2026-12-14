#include "sequence/bank.h"

void set_audio_config(void *config)
{
    gAudioWorkerHooks = config;
}
