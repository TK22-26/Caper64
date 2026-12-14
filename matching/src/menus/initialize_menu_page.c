#include "room_pak.h"
#include "screen_text.h"

extern u32 gMenuPreviewSongRomStart, gMenuPreviewSongRomEnd;
extern s32 gMenuPreviewEffectHandle, gMusicVolume, gEffectsVolume;
extern PakPanel gPakDirectoryPanels[];
extern u32 gPakDirectoryPanelCount;
extern PakPanel gNoticeMenuPanels[];
extern u32 gNoticeMenuPanelCount;
extern PakOption gNoticeMenuOptions[];
extern u32 gNoticeMenuOptionCount;
extern PakPanel gTitleMenuPanels[];
extern u32 gTitleMenuPanelCount;
extern PakOption gTitleMenuOptions[];
extern u32 gTitleMenuOptionCount;
extern PakPanel gMainMenuPanels[];
extern u32 gMainMenuPanelCount;
extern PakOption gMainMenuOptions[];
extern u32 gMainMenuOptionCount;
extern PakPanel gPauseMenuPanels[];
extern u32 gPauseMenuPanelCount;
extern PakOption gPauseMenuOptions[];
extern u32 gPauseMenuOptionCount;
extern PakPanel gSaveMenuPanels[];
extern u32 gSaveMenuPanelCount;
extern PakOption gSaveMenuOptions[];
extern u32 gSaveMenuOptionCount;
extern PakPanel gLoadMenuPanels[];
extern u32 gLoadMenuPanelCount;
extern PakOption gLoadMenuOptions[];
extern u32 gLoadMenuOptionCount;
extern PakPanel gAudioMenuPanels[];
extern u32 gAudioMenuPanelCount;
extern PakOption gAudioMenuOptions[];
extern u32 gAudioMenuOptionCount;
extern PakPanel gControlStyle0Panels[];
extern u32 gControlStyle0PanelCount;
extern PakOption gControlStyle0Options[];
extern u32 gControlStyle0OptionCount;
extern PakPanel gControlStyle1Panels[];
extern u32 gControlStyle1PanelCount;
extern PakOption gControlStyle1Options[];
extern u32 gControlStyle1OptionCount;

#define SET_PAGE(panels, panelCount, options, optionCount) { \
    gMenuPanels = (panels); \
    gMenuPanelCount = (panelCount); \
    gMenuOptions = (options); \
    gMenuOptionCount = (optionCount); \
}

s32 initialize_menu_page(void)
{
    s32 loaded = 0;
    s32 selected;
    u32 i;
    PakOption *option;

    gMenuPreviewEffectHandle = 0;
    gMenuPreviewMusicHandle = 0;
    gMenuPreviewSong = NULL;
    load_pak_font();
    bind_font_textures();
    switch (gMenuPage) {
    case 1:
        SET_PAGE(gPakDirectoryPanels, gPakDirectoryPanelCount, gPakDirectoryOptions, gPakDirectoryOptionCount);
        refresh_pak_directory();
        break;
    case 2:
        SET_PAGE(gNoticeMenuPanels, gNoticeMenuPanelCount, gNoticeMenuOptions, gNoticeMenuOptionCount);
        break;
    case 3:
        SET_PAGE(gTitleMenuPanels, gTitleMenuPanelCount, gTitleMenuOptions, gTitleMenuOptionCount);
        break;
    case 4:
        SET_PAGE(gMainMenuPanels, gMainMenuPanelCount, gMainMenuOptions, gMainMenuOptionCount);
        break;
    case 5:
        SET_PAGE(gPauseMenuPanels, gPauseMenuPanelCount, gPauseMenuOptions, gPauseMenuOptionCount);
        break;
    case 7:
        SET_PAGE(gSaveMenuPanels, gSaveMenuPanelCount, gSaveMenuOptions, gSaveMenuOptionCount);
        break;
    case 6:
        initialize_pak_status();
        SET_PAGE(gLoadMenuPanels, gLoadMenuPanelCount, gLoadMenuOptions, gLoadMenuOptionCount);
        break;
    case 8:
        SET_PAGE(gAudioMenuPanels, gAudioMenuPanelCount, gAudioMenuOptions, gAudioMenuOptionCount);
        option = find_pak_option(76, gAudioMenuOptions, gAudioMenuOptionCount, PAK_ANY);
        if (option) {
            option->value = gMusicVolume;
        }
        option = find_pak_option(77, gAudioMenuOptions, gAudioMenuOptionCount, PAK_ANY);
        if (option) {
            option->value = gEffectsVolume;
        }
        gMenuPreviewSong = load_rom_block(gMenuPreviewSongRomStart, gMenuPreviewSongRomEnd - gMenuPreviewSongRomStart);
        gMenuPreviewMusicHandle = 0;
        break;
    case 9:
        SET_PAGE(gControlStyle0Panels, gControlStyle0PanelCount, gControlStyle0Options, gControlStyle0OptionCount);
        break;
    case 10:
        SET_PAGE(gControlStyle1Panels, gControlStyle1PanelCount, gControlStyle1Options, gControlStyle1OptionCount);
        break;
    default:
        SET_PAGE(NULL, 0, NULL, 0);
        break;
    }

    if (gMenuPanels && gMenuPanelCount && gMenuOptions && gMenuOptionCount) {
        loaded = 1;
        for (i = 0; i < gMenuPanelCount; i++) {
            if (!gMenuPanels[i].label) {
                gMenuPanels[i].resource = resource_load_secondary(gResourceCatalog, gMenuPanels[i].name);
                if (!gMenuPanels[i].resource) {
                    loaded = 0;
                    break;
                }
            }
        }
        selected = 0;
        if (loaded) {
            for (i = 0; i < gMenuOptionCount; i++) {
                gMenuOptions[i].timer = 0;
                if (gMenuOptions[i].panel > 0 && !find_pak_panel(gMenuOptions[i].panel)) {
                    loaded = 0;
                    break;
                }
                if (gMenuOptions[i].focusPanel > 0 && !find_pak_panel(gMenuOptions[i].focusPanel)) {
                    loaded = 0;
                    break;
                }
                if (gMenuOptions[i].slider > 0 && !find_pak_panel(gMenuOptions[i].slider)) {
                    loaded = 0;
                    break;
                }
                if (gMenuOptions[i].selected) {
                    if (selected || !gMenuOptions[i].enabled || !gMenuOptions[i].visible) {
                        gMenuOptions[i].selected = 0;
                    } else {
                        selected = gMenuOptions[i].id;
                    }
                }
            }
        }
        if (!loaded) {
            release_menu_page();
        } else if (!selected) {
            for (i = 0; i < gMenuOptionCount; i++) {
                if (gMenuOptions[i].enabled && gMenuOptions[i].visible) {
                    gMenuOptions[i].selected = 1;
                    break;
                }
            }
        }
    }
    if (loaded) {
        handle_menu_action(MENU_MOVE);
    }
    return loaded;
}
