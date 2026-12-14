#include "common.h"
#include "sdk/filters.h"

s32 set_filter_parameter(AudioFilter *filter, s32 parameter, void *value)
{
    OutputFilter *output = (OutputFilter *)filter;

    switch (parameter) {
    case 1:
        filter->source = value;
        break;
    case 6:
        output->destination = value;
        break;
    }
    return 0;
}
