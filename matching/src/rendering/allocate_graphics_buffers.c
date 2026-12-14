#include "frame_buffers.h"

extern u8 D_800ADC10[], D_800AE420[], D_800AE620[], D_800AEE30[];
extern s32 D_800BB4F4, D_800BB174, D_800BB000, D_800B2FD0;
extern void *resource_allocate(u32 size);
extern void resource_deallocate(void *data);

s32 allocate_graphics_buffers(void) {
    D_800B0634 = resource_allocate(0x40000);
    if (D_800B0634 == NULL) {
        return 0;
    }
    D_800BB2A4[0] = resource_allocate(2 * 0xBF10);
    if (D_800BB2A4[0] == NULL) {
        resource_deallocate(D_800B0634);
        return 0;
    }
    D_800BB2A4[1] = D_800BB2A4[0] + 0xBF10 / sizeof(DisplayCommand);
    D_800BFDA0[0] = resource_allocate(2 * 0xD480);
    if (D_800BFDA0[0] == NULL) {
        resource_deallocate(D_800BB2A4[0]);
        resource_deallocate(D_800B0634);
        return 0;
    }
    D_800BFDA0[1] = D_800BFDA0[0] + 0xD480 / sizeof(RspMatrix);
    D_800BB0B8[0] = D_800AE620;
    D_800BB0B8[1] = D_800AE620 + 0x400;
    D_800AEE20[0] = D_800AEE30;
    D_800AEE20[1] = D_800AEE30 + 0xC00;
    D_800ADC04[0] = D_800ADC10;
    D_800ADC04[1] = D_800ADC10 + 0x400;
    D_800AE414[0] = (RspViewport *)D_800AE420;
    D_800AE414[1] = (RspViewport *)(D_800AE420 + 0x200);

    D_800BB4F4 = 480;
    D_800BB174 = 240;
    D_800BB000 = 10;
    D_800BFB6C[0] = (u16 *)(0x80400000 - 2 * 480 * 240 * sizeof(u16));
    D_800BFB6C[1] = (u16 *)(0x80400000 - 480 * 240 * sizeof(u16));
    D_800BAF80 = 0;
    D_800BB4C4 = 0;
    D_800B2FD0 = 1000;
    return 1;
}
