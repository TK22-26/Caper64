#include "common.h"
#include "sdk/pi_boot.h"
#include "sdk/video.h"
#include "sdk/memory.h"

typedef struct {
    u32 words[4];
} ExceptionVector;

extern s32 gConsoleInitFlag;
extern u64 gClockRate;
extern s32 gVideoClockHz;
extern u32 gResetType;
extern u8 gAppNmiBuffer[64];

#define BOOT_VECTOR(address) (*(ExceptionVector *)(address))

void initialize_console(void)
{
    u32 pif;

    /* Written during initialization. No later CPU read of this flag is known. */
    gConsoleInitFlag = 1;
    set_cpu_status(read_cpu_status() | 0x20000000);
    exchange_fp_control(0x01000800);
    set_watchpoint(0x04900000);
    while (serial_read(0x1FC007FC, &pif)) {
    }
    while (serial_write(0x1FC007FC, pif | 8)) {
    }

    BOOT_VECTOR(0x80000000) = BOOT_VECTOR(handle_exception);
    BOOT_VECTOR(0x80000080) = BOOT_VECTOR(handle_exception);
    BOOT_VECTOR(0x80000100) = BOOT_VECTOR(handle_exception);
    BOOT_VECTOR(0x80000180) = BOOT_VECTOR(handle_exception);
    write_back_data_cache((void *)0x80000000, 0x190);
    invalidate_instruction_cache((void *)0x80000000, 0x190);
    read_domain_timings();
    unmap_user_pages();
    map_debug_port();
    gClockRate = unsigned_long_quotient(gClockRate * 3, 4);
    if (!gResetType) {
        clear_bytes(gAppNmiBuffer, sizeof(gAppNmiBuffer));
    }
    if (gVideoStandard == VIDEO_PAL) {
        gVideoClockHz = 0x02F5B2D2;
    } else if (gVideoStandard == VIDEO_MPAL) {
        gVideoClockHz = 0x02E6025C;
    } else {
        gVideoClockHz = 0x02E6D354;
    }
    if (read_interrupt_cause() & 0x1000) {
        for (;;) {
        }
    }
    *(volatile u32 *)0xA4500008 = 1;
    AI_DAC_RATE = 0x3FFF;
    AI_BIT_RATE = 0xF;
}
