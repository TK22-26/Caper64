#ifndef CAPER64_SDK_PI_BOOT_H
#define CAPER64_SDK_PI_BOOT_H

#include "sdk/pi.h"

typedef struct {
    u8 type;
    u8 latency;
    u8 pageSize;
    u8 release;
    u8 pulse;
} PiTiming;

extern PiTiming gPiDomain1Timing;
extern PiTiming gPiDomain2Timing;

static __inline__ void read_domain_timings(void)
{
    gPiDomain1Timing.type = 7;
    gPiDomain2Timing.type = 7;
    gPiDomain1Timing.latency = PI_LATENCY_1;
    gPiDomain1Timing.pulse = PI_PULSE_1;
    gPiDomain1Timing.pageSize = PI_PAGE_1;
    gPiDomain1Timing.release = PI_RELEASE_1;
    gPiDomain2Timing.latency = PI_LATENCY_2;
    gPiDomain2Timing.pulse = PI_PULSE_2;
    gPiDomain2Timing.pageSize = PI_PAGE_2;
    gPiDomain2Timing.release = PI_RELEASE_2;
}

#endif
