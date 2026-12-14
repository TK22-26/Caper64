#include "room_script.h"

s32 allocate_script_buffers(void)
{
    D_800948EC = resource_allocate_clear(16);
    if (D_800948EC) {
        D_800948E8 = resource_allocate_clear(16);
        if (D_800948E8) {
            D_800948D4 = resource_allocate_clear(32);
            if (D_800948D4) {
                D_800948D0 = resource_allocate_clear(32);
                if (D_800948D0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}
