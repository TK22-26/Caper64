#ifndef CAPER_FRAME_BUFFERS_H
#define CAPER_FRAME_BUFFERS_H

#include "screen_graphics.h"
#include "display_list.h"

typedef struct {
    s16 scale[4], translate[4];
} RspViewport;

typedef struct {
    s16 whole[4][4];
    u16 fraction[4][4];
} RspMatrix;

typedef struct {
    void *code, *data;
} RspProgram;

extern u8 D_0008FF20[], D_0008FFD0[];
extern RspProgram D_8008FF10[];
extern RspViewport *D_800AE410, *D_800AE414[2];
extern RspMatrix *D_800BBA20, *D_800BFDA0[2];
extern u8 *D_800ADC00, *D_800ADC04[2], *D_800AEE20[2], *D_800BB0B8[2], *D_800B0634;
extern u16 *D_800BFB6C[2];
extern DisplayCommand *D_800BB2A4[2];
extern s32 D_800BAF80, D_800BB4C4;
extern u8 D_800B328C, D_800C02C0, D_800B329C;

void clear_scene_buffers(ScreenViewport *view, s32 clear);

#endif
