#include "room_script.h"

void clear_script_buffers(void)
{
    heap_fill(D_800948EC, 16, 0);
    heap_fill(D_800948E8, 16, 0);
    heap_fill(D_800948D4, 32, 0);
    heap_fill(D_800948D0, 32, 0);
    D_800BBB10 = -1;
}
