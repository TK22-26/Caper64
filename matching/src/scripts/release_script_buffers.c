#include "room_script.h"

void release_script_buffers(void)
{
    resource_deallocate(D_800948D4);
    resource_deallocate(D_800948EC);
    resource_deallocate(D_800948D0);
    resource_deallocate(D_800948E8);
}
