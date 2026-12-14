#include "frame_buffers.h"
#include "scheduler.h"

typedef struct {
    s16 type;
} GraphicsCompletion;

typedef struct {
    void *next;
    u32 state, flags;
    u16 *framebuffer;
    u32 type, taskFlags;
    u8 *boot;
    u32 bootBytes;
    void *code;
    u32 codeBytes;
    void *data;
    u32 dataBytes;
    u8 *stack;
    u32 stackBytes;
    u8 *output, *outputEnd;
    DisplayCommand *commands;
    u32 commandSize;
    u8 *yield;
    u32 yieldBytes;
    void *queue;
    GraphicsCompletion *completion;
    u8 reserved58[0x18];
} GraphicsTask;

extern u8 gRspBootCode[], gRspBootCodeEnd[];
extern GraphicsCompletion gGraphicsCompletionMessages[2];
extern GraphicsTask gGraphicsTasks[2];
extern u32 gDisplayCommandCount, gRspMatrixCount, gReflectionAxisPairCount;

void submit_scene_list(void *context) {
    EMIT(0xE9000000, 0);
    EMIT(0xDF000000, 0);

    gDisplayCommandCount =
        ((u32)gDisplayListCursor - (u32)gDisplayListBuffers[gFrameBufferIndex]) / sizeof(DisplayCommand);
    gRspMatrixCount =
        ((u32)gMatrixCursor - (u32)gRspMatrixBuffers[gFrameBufferIndex]) / sizeof(RspMatrix);
    gReflectionAxisPairCount =
        ((u32)gReflectionAxisCursor - (u32)gReflectionAxisBuffers[gFrameBufferIndex]) / 32;

    gGraphicsCompletionMessages[gFrameBufferIndex].type = 2;
    gGraphicsTasks[gFrameBufferIndex].commands = gDisplayListBuffers[gFrameBufferIndex];
    /* The task receives eight times the byte difference. The counter above counts packets. */
    gGraphicsTasks[gFrameBufferIndex].commandSize =
        ((u32)gDisplayListCursor - (u32)gDisplayListBuffers[gFrameBufferIndex]) * 8;
    gGraphicsTasks[gFrameBufferIndex].type = 1;
    gGraphicsTasks[gFrameBufferIndex].taskFlags = 4;
    gGraphicsTasks[gFrameBufferIndex].boot = gRspBootCode;
    gGraphicsTasks[gFrameBufferIndex].bootBytes = (u32)gRspBootCodeEnd - (u32)gRspBootCode;
    gGraphicsTasks[gFrameBufferIndex].code = gGraphicsRspPrograms[gGraphicsRspProgramIndex].code;
    gGraphicsTasks[gFrameBufferIndex].data = gGraphicsRspPrograms[gGraphicsRspProgramIndex].data;
    gGraphicsTasks[gFrameBufferIndex].dataBytes = 0x800;
    gGraphicsTasks[gFrameBufferIndex].stack = gGraphicsTaskStacks[gFrameBufferIndex];
    gGraphicsTasks[gFrameBufferIndex].stackBytes = 0x400;
    gGraphicsTasks[gFrameBufferIndex].output = gRspOutputBuffer;
    gGraphicsTasks[gFrameBufferIndex].outputEnd = gRspOutputBuffer + 0x40000;
    gGraphicsTasks[gFrameBufferIndex].yield = gGraphicsYieldBuffers[gFrameBufferIndex];
    gGraphicsTasks[gFrameBufferIndex].yieldBytes = 0xC00;
    gGraphicsTasks[gFrameBufferIndex].flags = 0x67;
    gGraphicsTasks[gFrameBufferIndex].queue = context;
    gGraphicsTasks[gFrameBufferIndex].completion = &gGraphicsCompletionMessages[gFrameBufferIndex];
    gGraphicsTasks[gFrameBufferIndex].next = NULL;
    gGraphicsTasks[gFrameBufferIndex].framebuffer = gColorFrameBuffers[gFrameBufferIndex];

    write_back_all_data_cache();
    send_message(scheduler_graphics_queue(&gSceneScheduler), &gGraphicsTasks[gFrameBufferIndex], BLOCK);
    gFrameBufferIndex ^= 1;
}
