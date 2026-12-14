#ifndef CAPER64_SDK_VIDEO_H
#define CAPER64_SDK_VIDEO_H

#include "sdk/messages.h"

typedef struct {
    u32 origin;
    u32 scale;
    u32 start;
    u32 burst;
    u32 interrupt;
} VideoField;

typedef struct {
    u8 type;
    u32 control;
    u32 width;
    u32 burst;
    u32 sync;
    u32 hSync;
    u32 leap;
    u32 start;
    u32 scale;
    u32 current;
    VideoField fields[2];
} VideoMode;

typedef struct {
    u16 state;
    u16 retrace;
    void *framebuffer;
    VideoMode *mode;
    u32 control;
    MessageQueue *queue;
    void *message;
    f32 xFactor;
    u16 xOffset;
    u32 xScale;
    f32 yFactor;
    u16 yOffset;
    u32 yScale;
} VideoContext;

/* The boot program records the console's video standard in low memory. */
extern u32 D_80000300;
#define VIDEO_STANDARD D_80000300
enum { VIDEO_PAL, VIDEO_NTSC, VIDEO_MPAL };

enum {
    VI_GAMMA_ON = 1,
    VI_GAMMA_OFF = 2,
    VI_GAMMA_DITHER_ON = 4,
    VI_GAMMA_DITHER_OFF = 8,
    VI_DIVOT_ON = 16,
    VI_DIVOT_OFF = 32,
    VI_DITHER_FILTER_ON = 64,
    VI_DITHER_FILTER_OFF = 128
};

extern VideoContext *D_80091CC0;
extern VideoContext *D_80091CC4;
extern s32 D_80090A1C;

#define CURRENT_VIDEO D_80091CC0
#define PENDING_VIDEO D_80091CC4
#define VIDEO_OFFSET D_80090A1C

#define VI_CONTROL (*(volatile u32 *)0xA4400000)
#define VI_ORIGIN  (*(volatile u32 *)0xA4400004)
#define VI_WIDTH   (*(volatile u32 *)0xA4400008)
#define VI_INTR    (*(volatile u32 *)0xA440000C)
#define VI_CURRENT (*(volatile u32 *)0xA4400010)
#define VI_BURST   (*(volatile u32 *)0xA4400014)
#define VI_V_SYNC  (*(volatile u32 *)0xA4400018)
#define VI_H_SYNC  (*(volatile u32 *)0xA440001C)
#define VI_LEAP    (*(volatile u32 *)0xA4400020)
#define VI_H_START (*(volatile u32 *)0xA4400024)
#define VI_V_START (*(volatile u32 *)0xA4400028)
#define VI_V_BURST (*(volatile u32 *)0xA440002C)
#define VI_X_SCALE (*(volatile u32 *)0xA4400030)
#define VI_Y_SCALE (*(volatile u32 *)0xA4400034)

enum {
    VIDEO_MODE = 1,
    VIDEO_SCALE_X = 2,
    VIDEO_SCALE_Y = 4,
    VIDEO_FEATURES = 8,
    VIDEO_BUFFER = 16,
    VIDEO_BLACK = 32,
    VIDEO_REPEAT_LINE = 64,
    VIDEO_Y_OFFSET = 128
};

void swap_video_context(void);
VideoContext *current_vi_context(void);
void *current_framebuffer(void);
void *pending_framebuffer(void);
void initialize_video_contexts(void);
void vi_select_mode(VideoMode *mode);
void vi_schedule_retrace(MessageQueue *queue, void *message, u32 count);
void vi_queue_framebuffer(void *buffer);
void vi_set_vertical_scale(f32 scale);
void vi_set_features(u32 features);
void set_video_blackout(u8 black);

#endif
