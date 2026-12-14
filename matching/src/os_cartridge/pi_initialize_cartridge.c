#include "common.h"
#include "sdk/pi.h"

extern s32 D_800906A0;
extern PiHandle D_800BB0F8;
void clear_bytes(void *buffer, s32 count);

#define CARTRIDGE D_800BB0F8

PiHandle *pi_initialize_cartridge(void)
{
    u32 latency, page, release, pulse;
    u32 timing;
    u32 saved;

    acquire_pi_access();
    if (!D_800906A0) {
        release_pi_access();
        return &CARTRIDGE;
    } else {
        D_800906A0 = 0;
        CARTRIDGE.type = 0;
        CARTRIDGE.base = 0xB0000000;
        CARTRIDGE.domain = 0;
        CARTRIDGE.speed = 0;
        clear_bytes(&CARTRIDGE.transfer, sizeof(CARTRIDGE.transfer));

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
        timing = *(volatile u32 *)(CARTRIDGE.base | 0xA0000000);
        PI_LATENCY_1 = latency;
        PI_PAGE_1 = page;
        PI_RELEASE_1 = release;
        PI_PULSE_1 = pulse;

        CARTRIDGE.latency = timing;
        CARTRIDGE.pageSize = (timing >> 16) & 0xF;
        CARTRIDGE.release = (timing >> 20) & 0xF;
        CARTRIDGE.pulse = timing >> 8;
        saved = disable_interrupts();
        CARTRIDGE.next = PI_HANDLES;
        PI_HANDLES = &CARTRIDGE;
        restore_interrupts(saved);
    }
    release_pi_access();
    return &CARTRIDGE;
}
