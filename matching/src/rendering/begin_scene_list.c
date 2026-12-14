#include "frame_buffers.h"

extern ScreenSprite *gCachedFontAtlas;
extern DisplayCommand *gFontCommandEnd;
extern s32 gFogEnd, gFogStart;
extern u8 gEnvironmentRed, gEnvironmentGreen, gEnvironmentBlue;

#define OPAQUE(r, g, b) (((u32)(r) << 24) | ((g) << 16) | ((b) << 8) | 255)

s32 begin_scene_list(void *projection, s32 clear) {
    gCachedFontAtlas = NULL;
    gFontCommandEnd = NULL;
    gReflectionAxisCursor = gReflectionAxisBuffers[gFrameBufferIndex];
    gRspViewportCursor = gRspViewportBuffers[gFrameBufferIndex];
    gMatrixCursor = gRspMatrixBuffers[gFrameBufferIndex];
    gDisplayListCursor = gDisplayListBuffers[gFrameBufferIndex];

    EMIT(0xE1000000, (u32)gGraphicsRspPrograms[gGraphicsRspProgramIndex].data);
    EMIT(0xDD0007FF, (u32)gGraphicsRspPrograms[gGraphicsRspProgramIndex].code);
    EMIT(0xDE000000, (u32)gSceneSetupList);
    clear_scene_buffers(projection, clear);
    EMIT(0xDE000000, (u32)gSpriteSetupList);
    SET_GEOMETRY(0x10000);
    PIPE_SYNC();
    EMIT(0xF9000000, 0xFFFFFFFF);
    EMIT(0xFB000000, OPAQUE(gEnvironmentRed, gEnvironmentGreen, gEnvironmentBlue));
    EMIT(0xF8000000, OPAQUE(gBackgroundRed, gBackgroundGreen, gBackgroundBlue));
    EMIT(0xDB080000, ((128000 / (gFogEnd - gFogStart)) << 16) |
         ((((500 - gFogStart) << 8) / (gFogEnd - gFogStart)) & 0xFFFF));
    PIPE_SYNC();
    CLEAR_GEOMETRY(0x10000);
    PIPE_SYNC();
    return gFrameBufferIndex;
}
