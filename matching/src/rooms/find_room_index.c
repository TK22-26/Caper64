#include "room_runtime.h"

s32 find_room_index(const char *name) {
    s32 result = -1;
    u32 index;

    for (index = 0; result == -1 && index < D_80086BC8[D_800BB9D0].roomCount; index++) {
        if (compare_strings(name, D_80086BC8[D_800BB9D0].names[index]) == 0) {
            result = index;
        }
    }
    return result;
}
