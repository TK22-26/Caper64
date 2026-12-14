#include "common.h"
#include "sdk/pi.h"
#include "sdk/memory.h"

extern s32 gCartridgeNeedsInit;
extern PiHandle gCartridgeHandle;

PiHandle *pi_initialize_cartridge(void)
{
    u32 latency, page, release, pulse;
    u32 timing;
    u32 saved;

    acquire_pi_access();
    if (!gCartridgeNeedsInit) {
        release_pi_access();
        return &gCartridgeHandle;
    } else {
        gCartridgeNeedsInit = 0;
        gCartridgeHandle.type = 0;
        gCartridgeHandle.base = 0xB0000000;
        gCartridgeHandle.domain = 0;
        gCartridgeHandle.speed = 0;
        clear_bytes(&gCartridgeHandle.transfer, sizeof(gCartridgeHandle.transfer));

        while (PI_STATUS & 3) {
        }
        latency = PI_LATENCY_1;
        page = PI_PAGE_1;
        release = PI_RELEASE_1;
        pulse = PI_PULSE_1;
        PI_LATENCY_1 = 0xFF;
        PI_PAGE_1 = 0;
        PI_RELEASE_1 = 3;
        PI_PULSE_1 = 0xFF;
        timing = *(volatile u32 *)(gCartridgeHandle.base | 0xA0000000);
        PI_LATENCY_1 = latency;
        PI_PAGE_1 = page;
        PI_RELEASE_1 = release;
        PI_PULSE_1 = pulse;

        gCartridgeHandle.latency = timing;
        gCartridgeHandle.pageSize = (timing >> 16) & 0xF;
        gCartridgeHandle.release = (timing >> 20) & 0xF;
        gCartridgeHandle.pulse = timing >> 8;
        saved = disable_interrupts();
        gCartridgeHandle.next = gPiHandles;
        gPiHandles = &gCartridgeHandle;
        restore_interrupts(saved);
    }
    release_pi_access();
    return &gCartridgeHandle;
}
