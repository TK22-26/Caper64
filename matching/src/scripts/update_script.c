#include "room_script.h"

s32 update_script(RoomScript *script, RoomActor *body, RoomScriptState *state,
                  s32 trigger, s32 direction, s32 value, RoomActor *other)
{
    return execute_event_script((const u8 *)(script->updateOffset + (u32)script), body, state,
                                trigger, direction, value, other);
}
