#include "game_controller.h"
#include "scheduler.h"

extern void *D_80095720[8];

void controller_worker(void *argument)
{
    void *event;
#if REVISION == 11
    s32 stopped = 0;
#endif

    for (;;) {
        receive_message(&D_800956D0, &event, BLOCK);
#if REVISION == 11
        if (stopped) {
            continue;
        }
#endif
        switch (*(s16 *)event) {
        case SCENE_RETRACE:
            if (!D_800C06A8) {
                D_800C06A8 = 2;
                request_pad_read(&D_800956E8);
                receive_message(&D_800956E8, D_80095720, BLOCK);
                parse_pad_input(D_80095B08);
                D_800C06A8 = 0;
            }
            break;
#if REVISION == 11
        case SCENE_RESET:
            stopped = 1;
            break;
#endif
        }
    }
}
