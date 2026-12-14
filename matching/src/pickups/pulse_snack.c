#include "room_actors.h"

void pulse_snack(RoomSnack *snack)
{
    if (snack->actor.suspended) {
        return;
    }
    if (snack->actor.brightness < 0xC00) {
        snack->step = 0x80;
        snack->actor.brightness = 0xBFF;
    }
    if (snack->actor.brightness >= 0xFFF) {
        snack->step = -0x80;
        snack->actor.brightness = 0xFFF;
    }
    snack->actor.brightness += snack->step;
}
