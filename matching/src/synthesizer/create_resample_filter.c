#include "common.h"
#include "sdk/filters.h"

void create_resample_filter(AudioResampler *resampler, AudioHeap *heap)
{
    initialize_signal_filter(&resampler->base, audio_resampler_pull, audio_resampler_set, 1);
    resampler->state = allocate_audio_block(NULL, 0, heap, 1, 32);
    resampler->phase = 0;
    resampler->first = 1;
    resampler->control = 0;
    resampler->unityPitch = 0;
    resampler->inputSamples = 0;
    resampler->outputSamples = 0;
    resampler->pitch.ratio = 1.0f;
}
