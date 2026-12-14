#ifndef CAPER64_SDK_PI_TIMING_H
#define CAPER64_SDK_PI_TIMING_H

#include "sdk/pi.h"

static __inline__ void sync_pi_timing(PiHandle *handle)
{
    while (PI_STATUS & 3) {
    }
    if (gPiDomainHandles[handle->domain]->type != handle->type) {
        PiHandle *current = gPiDomainHandles[handle->domain];

        if (handle->domain == 0) {
            if (current->latency != handle->latency) {
                PI_LATENCY_1 = handle->latency;
            }
            if (current->pageSize != handle->pageSize) {
                PI_PAGE_1 = handle->pageSize;
            }
            if (current->release != handle->release) {
                PI_RELEASE_1 = handle->release;
            }
            if (current->pulse != handle->pulse) {
                PI_PULSE_1 = handle->pulse;
            }
        } else {
            if (current->latency != handle->latency) {
                PI_LATENCY_2 = handle->latency;
            }
            if (current->pageSize != handle->pageSize) {
                PI_PAGE_2 = handle->pageSize;
            }
            if (current->release != handle->release) {
                PI_RELEASE_2 = handle->release;
            }
            if (current->pulse != handle->pulse) {
                PI_PULSE_2 = handle->pulse;
            }
        }
        current->type = handle->type;
        current->latency = handle->latency;
        current->pageSize = handle->pageSize;
        current->release = handle->release;
        current->pulse = handle->pulse;
    }
}

#endif
