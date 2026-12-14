#include "room_script.h"

s32 initialize_script(RoomScript *script, RoomActor *body, RoomScriptState *state,
                      s32 trigger, s32 direction, s32 value, RoomActor *other)
{
    return execute_event_script(script->commands, body, state,
                                trigger, direction, value, other);
}
