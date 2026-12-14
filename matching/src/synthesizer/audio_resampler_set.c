#include "common.h"
#include "sdk/filters.h"

s32 audio_resampler_set(AudioFilter *filter, s32 command, void *parameter)
{
    AudioResampler *resampler = (AudioResampler *)filter;

    switch (command) {
    case 1:
        filter->source = parameter;
        break;
    case 4:
        resampler->phase = 0;
        resampler->first = 1;
        resampler->control = 0;
        resampler->unityPitch = 0;
        if (filter->source != NULL) {
            filter->source->set(filter->source, 4, NULL);
        }
        break;
    case 9:
        resampler->control = 1;
        if (filter->source != NULL) {
            filter->source->set(filter->source, 9, NULL);
        }
        break;
    case 7:
        resampler->pitch.parameter = parameter;
        break;
    case 8:
        resampler->unityPitch = 1;
        break;
    default:
        if (filter->source != NULL) {
            filter->source->set(filter->source, command, parameter);
        }
        break;
    }
    return 0;
}
