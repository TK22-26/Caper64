#include "room_runtime.h"

s32 load_room_blocks(s32 index) {
    D_800B2F70 = LOAD_ROOM_BLOCK(D_80086BC8[D_800BB9D0].meshes[index]);
    if (D_800B2F70 != NULL) {
        D_800BB010 = LOAD_ROOM_BLOCK(D_80086BC8[D_800BB9D0].scripts[index]);
        if (D_800BB010 != NULL) {
            return 1;
        }
        resource_deallocate(D_800B2F70);
    }
    return 0;
}
