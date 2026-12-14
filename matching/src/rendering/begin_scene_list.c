#include "frame_buffers.h"

extern ScreenSprite *D_800BB9E0;
extern DisplayCommand *D_800C06AC;
extern s32 D_800B2FD0, D_800BB000;
extern u8 D_800C15D0, D_800BAFEC, D_800BB0B1;

#define OPAQUE(r, g, b) (((u32)(r) << 24) | ((g) << 16) | ((b) << 8) | 255)

s32 begin_scene_list(void *projection, s32 clear) {
    D_800BB9E0 = NULL;
    D_800C06AC = NULL;
    D_800ADC00 = D_800ADC04[D_800BAF80];
    D_800AE410 = D_800AE414[D_800BAF80];
    D_800BBA20 = D_800BFDA0[D_800BAF80];
    D_800C02C4 = D_800BB2A4[D_800BAF80];

    EMIT(0xE1000000, (u32)D_8008FF10[D_800BB4C4].data);
    EMIT(0xDD0007FF, (u32)D_8008FF10[D_800BB4C4].code);
    EMIT(0xDE000000, (u32)D_0008FF20);
    clear_scene_buffers(projection, clear);
    EMIT(0xDE000000, (u32)D_0008FFD0);
    SET_GEOMETRY(0x10000);
    PIPE_SYNC();
    EMIT(0xF9000000, 0xFFFFFFFF);
    EMIT(0xFB000000, OPAQUE(D_800C15D0, D_800BAFEC, D_800BB0B1));
    EMIT(0xF8000000, OPAQUE(D_800B328C, D_800C02C0, D_800B329C));
    EMIT(0xDB080000, ((128000 / (D_800B2FD0 - D_800BB000)) << 16) |
         ((((500 - D_800BB000) << 8) / (D_800B2FD0 - D_800BB000)) & 0xFFFF));
    PIPE_SYNC();
    CLEAR_GEOMETRY(0x10000);
    PIPE_SYNC();
    return D_800BAF80;
}
