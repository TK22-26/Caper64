#include "room_script.h"

extern s32 D_800B2FE8;
void begin_courage_boost(void);
void end_courage_boost(void);

void toggle_courage_boost(void)
{
    if (D_800B2FE8) {
        end_courage_boost();
    } else {
        begin_courage_boost();
    }
}
