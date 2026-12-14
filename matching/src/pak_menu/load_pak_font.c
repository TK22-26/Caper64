#include "room_pak.h"

extern void *D_800C0D88;
extern const char D_800936E0[];
extern void *D_8008661C;
void *resource_load_secondary(void *assets, const char *name);

void load_pak_font(void)
{
    D_8008661C = resource_load_secondary(D_800C0D88, D_800936E0);
}
