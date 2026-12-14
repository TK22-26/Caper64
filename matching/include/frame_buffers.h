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

extern u8 gSceneSetupList[], gSpriteSetupList[];
extern RspProgram gGraphicsRspPrograms[];
extern RspViewport *gRspViewportCursor, *gRspViewportBuffers[2];
extern RspMatrix *gMatrixCursor, *gRspMatrixBuffers[2];
extern u8 *gReflectionAxisCursor, *gReflectionAxisBuffers[2];
extern u8 *gGraphicsYieldBuffers[2], *gGraphicsTaskStacks[2], *gRspOutputBuffer;
extern u16 *gColorFrameBuffers[2];
extern DisplayCommand *gDisplayListBuffers[2];
extern s32 gFrameBufferIndex, gGraphicsRspProgramIndex;

void clear_scene_buffers(ScreenViewport *view, s32 clear);

void reflection_axes(void *dest, f32 eyeX, f32 eyeY, f32 eyeZ,
                     f32 atX, f32 atY, f32 atZ, f32 upX, f32 upY, f32 upZ);
void pack_homogeneous_matrix(Basis *source, RspMatrix *matrix);
void copy_with_translation(Vector3 *translation, u32 *src, RspMatrix *dest);

extern ScreenSprite *gCachedFontAtlas;
extern DisplayCommand *gFontCommandEnd;

#endif
