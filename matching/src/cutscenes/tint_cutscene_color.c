#include "room_actors.h"

void tint_cutscene_color(u32 scale, u8 *source, u8 *destination)
{
    u32 value;

    value = source[0];
    value = (value * scale) >> 12;
    if (value > 255) {
        value = 255;
    }
    destination[0] = value;

    value = source[1];
    value = (value * scale) >> 12;
    if (value > 255) {
        value = 255;
    }
    destination[1] = value;

    value = source[2];
    value = (value * scale) >> 12;
    if (value > 255) {
        value = 255;
    }
    destination[2] = value;
}
