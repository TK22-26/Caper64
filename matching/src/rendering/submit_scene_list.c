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

extern u8 D_80080040[], D_80080110[];
extern GraphicsCompletion D_800B0630[2];
extern GraphicsTask D_800C14C8[2];
extern u32 D_800C0234, D_800B2FC8, D_800BFB78;
extern void write_back_all_data_cache(void);

void submit_scene_list(void *context) {
    EMIT(0xE9000000, 0);
    EMIT(0xDF000000, 0);

    D_800C0234 = ((u32)D_800C02C4 - (u32)D_800BB2A4[D_800BAF80]) / sizeof(DisplayCommand);
    D_800B2FC8 = ((u32)D_800BBA20 - (u32)D_800BFDA0[D_800BAF80]) / sizeof(RspMatrix);
    D_800BFB78 = ((u32)D_800ADC00 - (u32)D_800ADC04[D_800BAF80]) / 32;

    D_800B0630[D_800BAF80].type = 2;
    D_800C14C8[D_800BAF80].commands = D_800BB2A4[D_800BAF80];
    /* The task receives eight times the byte difference. The counter above counts packets. */
    D_800C14C8[D_800BAF80].commandSize = ((u32)D_800C02C4 - (u32)D_800BB2A4[D_800BAF80]) * 8;
    D_800C14C8[D_800BAF80].type = 1;
    D_800C14C8[D_800BAF80].taskFlags = 4;
    D_800C14C8[D_800BAF80].boot = D_80080040;
    D_800C14C8[D_800BAF80].bootBytes = (u32)D_80080110 - (u32)D_80080040;
    D_800C14C8[D_800BAF80].code = D_8008FF10[D_800BB4C4].code;
    D_800C14C8[D_800BAF80].data = D_8008FF10[D_800BB4C4].data;
    D_800C14C8[D_800BAF80].dataBytes = 0x800;
    D_800C14C8[D_800BAF80].stack = D_800BB0B8[D_800BAF80];
    D_800C14C8[D_800BAF80].stackBytes = 0x400;
    D_800C14C8[D_800BAF80].output = D_800B0634;
    D_800C14C8[D_800BAF80].outputEnd = D_800B0634 + 0x40000;
    D_800C14C8[D_800BAF80].yield = D_800AEE20[D_800BAF80];
    D_800C14C8[D_800BAF80].yieldBytes = 0xC00;
    D_800C14C8[D_800BAF80].flags = 0x67;
    D_800C14C8[D_800BAF80].queue = context;
    D_800C14C8[D_800BAF80].completion = &D_800B0630[D_800BAF80];
    D_800C14C8[D_800BAF80].next = NULL;
    D_800C14C8[D_800BAF80].framebuffer = D_800BFB6C[D_800BAF80];

    write_back_all_data_cache();
    send_message(scheduler_graphics_queue(&D_800C0E20), &D_800C14C8[D_800BAF80], BLOCK);
    D_800BAF80 ^= 1;
}
