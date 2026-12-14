#include "game_controller.h"
#include "scheduler.h"
#include "sdk/pfs.h"

typedef struct {
    s32 rumble;
    u8 reserved[20];
} ControllerPort;

extern void *D_80095700[8], *D_80095720[8];
extern PadStatus D_80095740[4];
extern Pak D_80095750[4];
extern Thread D_800958F0;
extern SceneClient D_80095AA0;
extern ControllerPort D_80095AA8[4];
/* The controller stack ends just before the inventory art pointer. */
extern void *D_800BB4C0;

s32 controller_initialize(s32 *count, s32 priority)
{
    u8 connected;
    s32 done;
    s32 port;

    *count = 0;
    create_message_queue(&D_800956E8, D_80095720, 8);
    register_event(5, &D_800956E8, NULL);
    initialize_controller_ports(&D_800956E8, &connected, D_80095740);

    done = 0;
    for (port = 0; !done && port < 4; port++) {
        if (((connected >> port) & 1) && !(D_80095740[port].error & 8) &&
            (D_80095740[port].type & 0x1F07) == 5) {
            (*count)++;
            D_80095AA8[port].rumble = 0;
            if (pfs_initialize(&D_800956E8, &D_80095750[port], port) == PAK_WRONG_DEVICE &&
                rumble_initialize(&D_800956E8, &D_80095750[port], port) == 0) {
                D_80095AA8[port].rumble = 1;
            }
        } else {
            done = 1;
        }
    }
    D_80095B30 = *count;
    set_pad_count(D_80095B30);

    create_message_queue(&D_800956D0, D_80095700, 8);
    scheduler_add_client(&D_800C0E20, &D_80095AA0, &D_800956D0);
    D_800C06A8 = 0;
    initialize_thread(&D_800958F0, 1, controller_worker, NULL, &D_800BB4C0, priority);
    start_thread(&D_800958F0);
    return 1;
}
