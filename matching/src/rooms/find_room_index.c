#include "room_runtime.h"
#include "game_strings.h"

s32 find_room_index(const char *name) {
    s32 result = -1;
    u32 index;

    for (index = 0; result == -1 && index < gEpisodeRooms[gEpisodeIndex].roomCount; index++) {
        if (compare_strings(name, gEpisodeRooms[gEpisodeIndex].names[index]) == 0) {
            result = index;
        }
    }
    return result;
}
