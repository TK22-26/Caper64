#include "room_runtime.h"

void release_room_actors(void) {
    u32 i;

    if (gRoomObjectIndex != NULL) {
        object_release_index(gRoomObjectIndex);
        gRoomObjectIndex = NULL;
    }
    object_destroy_all(gCutsceneDirectors);
    object_destroy_all(gRoomActorList);
    object_destroy_all(gRoomProps);
    object_destroy_all(gItemPreviewList);
    for (i = 0; i < 1; i++) {
        gActiveCamera[i] = NULL;
    }
}
