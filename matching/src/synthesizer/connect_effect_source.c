#include "common.h"
#include "sdk/filters.h"

s32 connect_effect_source(AudioFilter *filter, s32 parameter, void *value)
{
    if (parameter == 1) {
        filter->source = value;
    }
    return 0;
}
