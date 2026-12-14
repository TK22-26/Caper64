#ifndef CAPER_ROOM_STEERING_H
#define CAPER_ROOM_STEERING_H

#include "game_controller.h"
#include "room_motion.h"

enum {
    PAD_RIGHT = 0x100, PAD_LEFT = 0x200, PAD_DOWN = 0x400, PAD_UP = 0x800,
    PAD_TURN = PAD_LEFT | PAD_RIGHT
};

void square_components(RoomPoint *point, RoomPoint *squares);
f32 sqrtf(f32 value);

#endif
