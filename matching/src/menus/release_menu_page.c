#include "room_pak.h"

void retire_music_buffer(void *song, s32 handle, s32 fade);
void resource_evict_secondary(void *archive, void *resource);

void release_menu_page(void)
{
    u32 i;

    if (D_80086EA4) {
        retire_music_buffer(D_80086EA4, D_80086EA0, 0);
        D_80086EA4 = NULL;
        D_80086EA0 = 0;
    }
    for (i = 0; i < D_80086EB0; i++) {
        if (!D_80086EAC[i].label) {
            resource_evict_secondary(D_800C0D88, D_80086EAC[i].resource);
            D_80086EAC[i].resource = NULL;
        }
    }
    D_80086EAC = NULL;
    D_80086EB0 = 0;
    D_80086EB4 = NULL;
    D_80086EB8 = 0;
}
