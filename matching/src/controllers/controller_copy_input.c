#include "game_controller.h"

void resource_copy_bytes(const void *src, void *dest, u32 length);

s32 controller_copy_input(PadInput *destination)
{
    resource_copy_bytes(D_80095B08, destination, D_80095B30 * sizeof(PadInput));
    return 1;
}
