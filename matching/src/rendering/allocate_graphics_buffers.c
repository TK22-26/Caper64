#include "frame_buffers.h"
#include "heap.h"
#include "startup.h"

extern u8 gReflectionAxisStorage[], gRspViewportStorage[], gGraphicsTaskStackStorage[], gGraphicsYieldStorage[];
extern s32 gScreenWidth, gScreenHeight, gFogStart, gFogEnd;

s32 allocate_graphics_buffers(void) {
    gRspOutputBuffer = resource_allocate(0x40000);
    if (gRspOutputBuffer == NULL) {
        return 0;
    }
    gDisplayListBuffers[0] = resource_allocate(2 * 0xBF10);
    if (gDisplayListBuffers[0] == NULL) {
        resource_deallocate(gRspOutputBuffer);
        return 0;
    }
    gDisplayListBuffers[1] = gDisplayListBuffers[0] + 0xBF10 / sizeof(DisplayCommand);
    gRspMatrixBuffers[0] = resource_allocate(2 * 0xD480);
    if (gRspMatrixBuffers[0] == NULL) {
        resource_deallocate(gDisplayListBuffers[0]);
        resource_deallocate(gRspOutputBuffer);
        return 0;
    }
    gRspMatrixBuffers[1] = gRspMatrixBuffers[0] + 0xD480 / sizeof(RspMatrix);
    gGraphicsTaskStacks[0] = gGraphicsTaskStackStorage;
    gGraphicsTaskStacks[1] = gGraphicsTaskStackStorage + 0x400;
    gGraphicsYieldBuffers[0] = gGraphicsYieldStorage;
    gGraphicsYieldBuffers[1] = gGraphicsYieldStorage + 0xC00;
    gReflectionAxisBuffers[0] = gReflectionAxisStorage;
    gReflectionAxisBuffers[1] = gReflectionAxisStorage + 0x400;
    gRspViewportBuffers[0] = (RspViewport *)gRspViewportStorage;
    gRspViewportBuffers[1] = (RspViewport *)(gRspViewportStorage + 0x200);

    gScreenWidth = 480;
    gScreenHeight = 240;
    gFogStart = 10;
    gColorFrameBuffers[0] = (u16 *)(0x80400000 - 2 * 480 * 240 * sizeof(u16));
    gColorFrameBuffers[1] = (u16 *)(0x80400000 - 480 * 240 * sizeof(u16));
    gFrameBufferIndex = 0;
    gGraphicsRspProgramIndex = 0;
    gFogEnd = 1000;
    return 1;
}
