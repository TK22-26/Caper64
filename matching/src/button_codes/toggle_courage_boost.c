#include "game_controller.h"
#include "room_script.h"

void toggle_courage_boost(u32 index)
{
    if (gCourageBoostActive) {
        end_courage_boost();
    } else {
        begin_courage_boost();
    }
}
