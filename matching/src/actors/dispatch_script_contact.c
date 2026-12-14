#include "room_script.h"

s32 dispatch_script_contact(RoomActor *actor, RoomActor *other)
{
    switch (other->kind) {
    case 4:
        return script_contact_player(actor, other);
    case 12:
        if (actor != other) {
            return script_contact_actor(other, actor);
        }
        return 0;
    }
    return 0;
}
