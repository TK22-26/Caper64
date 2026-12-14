#include "common.h"
#include "scheduler.h"
#include "sdk/pi.h"

extern VideoMode gNtscGameMode, gMpalGameMode, gPalGameMode;
extern VideoMode gGameVideoMode;
extern MessageQueue gPiCommandQueue, gSecondaryVideoQueue;
extern void *gPiCommandMessages[50], *gFrameEventMessages[8], *gSecondaryVideoMessages[8];
extern SceneClient gFrameSchedulerClient;

s32 initialize_video_scheduler(void)
{
    pi_initialize_manager(150, &gPiCommandQueue, gPiCommandMessages, 50);
    create_message_queue(&gFrameQueue, gFrameEventMessages, 8);
    create_message_queue(&gSecondaryVideoQueue, gSecondaryVideoMessages, 8);

    switch ((s32)gVideoStandard) {
    case VIDEO_NTSC:
        gGameVideoMode = gNtscGameMode;
        break;
    case VIDEO_MPAL:
        gGameVideoMode = gMpalGameMode;
        break;
    case VIDEO_PAL:
        gGameVideoMode = gPalGameMode;
        break;
    }
    gGameVideoMode.width = 480;
    gGameVideoMode.scale = 0x300;
    gGameVideoMode.fields[0].origin = 960;
    gGameVideoMode.fields[0].scale = 0x400;
    gGameVideoMode.fields[1].origin = 960;
    gGameVideoMode.fields[1].scale = 0x400;
    scheduler_initialize(&gSceneScheduler, &gGameVideoMode, 1);
    scheduler_add_client(&gSceneScheduler, &gFrameSchedulerClient, &gFrameQueue);
    vi_set_features(VI_GAMMA_OFF);
    vi_set_features(VI_GAMMA_DITHER_OFF);
    vi_set_features(VI_DIVOT_ON);
    vi_set_features(VI_DITHER_FILTER_ON);
    return 1;
}
