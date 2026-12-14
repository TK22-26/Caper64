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

extern PiTiming D_800BB77C;
extern PiTiming D_800B33A4;

static __inline__ void read_domain_timings(void)
{
    D_800BB77C.type = 7;
    D_800B33A4.type = 7;
    D_800BB77C.latency = PI_LATENCY_1;
    D_800BB77C.pulse = PI_PULSE_1;
    D_800BB77C.pageSize = PI_PAGE_1;
    D_800BB77C.release = PI_RELEASE_1;
    D_800B33A4.latency = PI_LATENCY_2;
    D_800B33A4.pulse = PI_PULSE_2;
    D_800B33A4.pageSize = PI_PAGE_2;
    D_800B33A4.release = PI_RELEASE_2;
}

#endif
