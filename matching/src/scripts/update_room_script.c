#include "room_script.h"

s32 update_room_script(RoomScript *script, RoomActor *body, RoomScriptState *state,
                       s32 trigger, s32 direction, s32 value, RoomActor *other)
{
    s32 result = 0;

    switch (state->mode) {
    case 0:
        result = execute_event_script((const u8 *)(script->updateOffset + (u32)script), body, state,
                                      trigger, direction, value, other);
        break;
    case 1:
        if (D_800BB014 != 3) {
            object_resume_all();
            sync_player_heading(D_800BBA80);
            state->mode = 0;
        }
        break;
    case 2:
        break;
    }
    return result;
}
