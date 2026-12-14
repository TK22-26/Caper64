#include "common.h"
#include "sdk/pi_boot.h"
#include "sdk/video.h"

typedef struct {
    u32 words[4];
} ExceptionVector;

extern s32 D_800C0BD0;
extern u64 D_80091BC0;
extern s32 D_80091BC8;
extern u32 D_8000030C;
extern u8 D_8000031C[64];

void handle_exception(void);
u32 read_cpu_status(void);
u32 read_interrupt_cause(void);
void set_cpu_status(u32 status);
u32 exchange_fp_control(u32 control);
void set_watchpoint(u32 address);
s32 serial_read(u32 address, u32 *value);
s32 serial_write(u32 address, u32 value);
void invalidate_instruction_cache(void *address, s32 size);
void unmap_user_pages(void);
void map_debug_port(void);
void clear_bytes(void *buffer, s32 size);
u64 unsigned_long_quotient(u64 dividend, u64 divisor);

#define BOOT_VECTOR(address) (*(ExceptionVector *)(address))

void initialize_console(void)
{
    u32 pif;

    D_800C0BD0 = 1;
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
    D_80091BC0 = unsigned_long_quotient(D_80091BC0 * 3, 4);
    if (!D_8000030C) {
        clear_bytes(D_8000031C, sizeof(D_8000031C));
    }
    if (VIDEO_STANDARD == VIDEO_PAL) {
        D_80091BC8 = 0x02F5B2D2;
    } else if (VIDEO_STANDARD == VIDEO_MPAL) {
        D_80091BC8 = 0x02E6025C;
    } else {
        D_80091BC8 = 0x02E6D354;
    }
    if (read_interrupt_cause() & 0x1000) {
        for (;;) {
        }
    }
    *(volatile u32 *)0xA4500008 = 1;
    AI_DAC_RATE = 0x3FFF;
    AI_BIT_RATE = 0xF;
}
