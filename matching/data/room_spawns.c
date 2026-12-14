#include "room_runtime.h"

/* The two prop kinds share a constructor. Their contact handlers differ. */
SpawnHandler gRoomSpawnHandlers[] = {
    create_room_prop,
    create_script_actor,
    spawn_snack,
    create_room_prop,
};
