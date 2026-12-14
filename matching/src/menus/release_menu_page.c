#include "room_pak.h"
#include "audio_transition.h"

void release_menu_page(void)
{
    u32 i;

    if (gMenuPreviewSong) {
        retire_music_buffer(gMenuPreviewSong, gMenuPreviewMusicHandle, 0);
        gMenuPreviewSong = NULL;
        gMenuPreviewMusicHandle = 0;
    }
    for (i = 0; i < gMenuPanelCount; i++) {
        if (!gMenuPanels[i].label) {
            resource_evict_secondary(gResourceCatalog, gMenuPanels[i].resource);
            gMenuPanels[i].resource = NULL;
        }
    }
    gMenuPanels = NULL;
    gMenuPanelCount = 0;
    gMenuOptions = NULL;
    gMenuOptionCount = 0;
}
