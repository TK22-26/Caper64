#include "room_script.h"

extern s32 gCourageBoostActive;

void toggle_courage_boost(void)
{
    if (gCourageBoostActive) {
        end_courage_boost();
    } else {
        begin_courage_boost();
    }
}
