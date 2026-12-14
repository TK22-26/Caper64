#include "common.h"
#include "sdk/filters.h"

s32 configure_legacy_envelope(AudioFilter *filter, s32 command, void *parameter)
{
    AudioEnvelope *env = (AudioEnvelope *)filter;

    switch (command) {
    case 1:
        filter->source = parameter;
        break;
    case 3:
        if (env->tail != NULL) {
            env->tail->next = parameter;
        } else {
            env->head = parameter;
        }
        env->tail = parameter;
        break;
    case 4:
        env->first = 1;
        env->motion = 0;
        env->volume = 1;
        if (filter->source != NULL) {
            filter->source->set(filter->source, 4, parameter);
        }
        break;
    case 9:
        env->motion = 1;
        if (filter->source != NULL) {
            filter->source->set(filter->source, 9, parameter);
        }
        break;
    default:
        if (filter->source != NULL) {
            filter->source->set(filter->source, command, parameter);
        }
        break;
    }
    return 0;
}
