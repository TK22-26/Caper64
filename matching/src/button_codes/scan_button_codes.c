#include "common.h"
#include "game_controller.h"

void scan_button_codes(u16 *current, u16 *previous)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        u32 pressed = *current;
        u32 button = gButtonCodes[i].sequence[gButtonCodes[i].cursor];
        if ((pressed & button) && !(*previous & button)) {
            gButtonCodes[i].cursor++;
            if (gButtonCodes[i].cursor >= gButtonCodes[i].count) {
                gButtonCodes[i].cursor = 0;
                gButtonCodes[i].callback(i);
            }
        } else if (*current && !*previous) {
            gButtonCodes[i].cursor = 0;
        }
    }
}
