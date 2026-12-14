#include "common.h"
#include "sdk/filters.h"

void initialize_signal_filter(AudioFilter *filter, AudioPull *pull, AudioSet *set, s32 type)
{
    filter->source = NULL;
    filter->pull = pull;
    filter->set = set;
    filter->input = 0;
    filter->output = 0;
    filter->type = type;
}
