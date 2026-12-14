#include "game_controller.h"
#include "heap.h"

s32 controller_copy_input(PadInput *destination)
{
    resource_copy_bytes(gControllerInputs, destination, gActivePadCount * sizeof(PadInput));
    return 1;
}
