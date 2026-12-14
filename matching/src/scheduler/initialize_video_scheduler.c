#include "common.h"
#include "scheduler.h"
#include "sdk/pi.h"

extern VideoMode D_80090AC0, D_80091380, D_80090F20;
extern VideoMode D_800BB040;
extern MessageQueue D_800C14B0, D_800C0240;
extern void *D_800B5880[50], *D_800B32F0[8], *D_800BB0C8[8];
extern SceneClient D_800B32A0;

s32 initialize_video_scheduler(void)
{
    pi_initialize_manager(150, &D_800C14B0, D_800B5880, 50);
    create_message_queue(&D_800C07C8, D_800B32F0, 8);
    create_message_queue(&D_800C0240, D_800BB0C8, 8);

    switch ((s32)VIDEO_STANDARD) {
    case VIDEO_NTSC:
        D_800BB040 = D_80090AC0;
        break;
    case VIDEO_MPAL:
        D_800BB040 = D_80091380;
        break;
    case VIDEO_PAL:
        D_800BB040 = D_80090F20;
        break;
    }
    D_800BB040.width = 480;
    D_800BB040.scale = 0x300;
    D_800BB040.fields[0].origin = 960;
    D_800BB040.fields[0].scale = 0x400;
    D_800BB040.fields[1].origin = 960;
    D_800BB040.fields[1].scale = 0x400;
    scheduler_initialize(&D_800C0E20, &D_800BB040, 1);
    scheduler_add_client(&D_800C0E20, &D_800B32A0, &D_800C07C8);
    vi_set_features(VI_GAMMA_OFF);
    vi_set_features(VI_GAMMA_DITHER_OFF);
    vi_set_features(VI_DIVOT_ON);
    vi_set_features(VI_DITHER_FILTER_ON);
    return 1;
}
