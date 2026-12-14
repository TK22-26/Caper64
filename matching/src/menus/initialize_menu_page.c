#include "room_pak.h"

extern u32 D_800866D8, D_800866DC;
extern s32 D_80086E9C, D_80086EE0, D_80086EDC;
extern PakPanel D_80087720[];
extern u32 D_800879C0;
extern PakPanel D_80088154[];
extern u32 D_800881B4;
extern PakOption D_800881B8[];
extern u32 D_800882CC;
extern PakPanel D_800882D0[];
extern u32 D_80088390;
extern PakOption D_80088394[];
extern u32 D_80088504;
extern PakPanel D_80088510[];
extern u32 D_800885F0;
extern PakOption D_800885F4[];
extern u32 D_8008881C;
extern PakPanel D_80088820[];
extern u32 D_80088960;
extern PakOption D_80088964[];
extern u32 D_80088C44;
extern PakPanel D_800893DC[];
extern u32 D_8008955C;
extern PakOption D_80089560[];
extern u32 D_800899B0;
extern PakPanel D_80088E04[];
extern u32 D_80088F84;
extern PakOption D_80088F88[];
extern u32 D_800893D8;
extern PakPanel D_80088C48[];
extern u32 D_80088CE8;
extern PakOption D_80088CEC[];
extern u32 D_80088E00;
extern PakPanel D_800899B4[];
extern u32 D_800899D4;
extern PakOption D_800899D8[];
extern u32 D_80089AEC;
extern PakPanel D_80089AF0[];
extern u32 D_80089B10;
extern PakOption D_80089B14[];
extern u32 D_80089C28;

void load_pak_font(void);
s32 bind_font_textures(void);
void *load_rom_block(u32 start, u32 length);
void *resource_load_secondary(void *archive, char *name);

#define SET_PAGE(panels, panelCount, options, optionCount) { \
    D_80086EAC = (panels); \
    D_80086EB0 = (panelCount); \
    D_80086EB4 = (options); \
    D_80086EB8 = (optionCount); \
}

s32 initialize_menu_page(void)
{
    s32 loaded = 0;
    s32 selected;
    u32 i;
    PakOption *option;

    D_80086E9C = 0;
    D_80086EA0 = 0;
    D_80086EA4 = NULL;
    load_pak_font();
    bind_font_textures();
    switch (D_80086EBC) {
    case 1:
        SET_PAGE(D_80087720, D_800879C0, D_800879C4, D_80088150);
        refresh_pak_directory();
        break;
    case 2:
        SET_PAGE(D_80088154, D_800881B4, D_800881B8, D_800882CC);
        break;
    case 3:
        SET_PAGE(D_800882D0, D_80088390, D_80088394, D_80088504);
        break;
    case 4:
        SET_PAGE(D_80088510, D_800885F0, D_800885F4, D_8008881C);
        break;
    case 5:
        SET_PAGE(D_80088820, D_80088960, D_80088964, D_80088C44);
        break;
    case 7:
        SET_PAGE(D_800893DC, D_8008955C, D_80089560, D_800899B0);
        break;
    case 6:
        initialize_pak_status();
        SET_PAGE(D_80088E04, D_80088F84, D_80088F88, D_800893D8);
        break;
    case 8:
        SET_PAGE(D_80088C48, D_80088CE8, D_80088CEC, D_80088E00);
        option = find_pak_option(76, D_80088CEC, D_80088E00, PAK_ANY);
        if (option) {
            option->value = D_80086EE0;
        }
        option = find_pak_option(77, D_80088CEC, D_80088E00, PAK_ANY);
        if (option) {
            option->value = D_80086EDC;
        }
        D_80086EA4 = load_rom_block(D_800866D8, D_800866DC - D_800866D8);
        D_80086EA0 = 0;
        break;
    case 9:
        SET_PAGE(D_800899B4, D_800899D4, D_800899D8, D_80089AEC);
        break;
    case 10:
        SET_PAGE(D_80089AF0, D_80089B10, D_80089B14, D_80089C28);
        break;
    default:
        SET_PAGE(NULL, 0, NULL, 0);
        break;
    }

    if (D_80086EAC && D_80086EB0 && D_80086EB4 && D_80086EB8) {
        loaded = 1;
        for (i = 0; i < D_80086EB0; i++) {
            if (!D_80086EAC[i].label) {
                D_80086EAC[i].resource = resource_load_secondary(D_800C0D88, D_80086EAC[i].name);
                if (!D_80086EAC[i].resource) {
                    loaded = 0;
                    break;
                }
            }
        }
        selected = 0;
        if (loaded) {
            for (i = 0; i < D_80086EB8; i++) {
                D_80086EB4[i].timer = 0;
                if (D_80086EB4[i].panel > 0 && !find_pak_panel(D_80086EB4[i].panel)) {
                    loaded = 0;
                    break;
                }
                if (D_80086EB4[i].focusPanel > 0 && !find_pak_panel(D_80086EB4[i].focusPanel)) {
                    loaded = 0;
                    break;
                }
                if (D_80086EB4[i].slider > 0 && !find_pak_panel(D_80086EB4[i].slider)) {
                    loaded = 0;
                    break;
                }
                if (D_80086EB4[i].selected) {
                    if (selected || !D_80086EB4[i].enabled || !D_80086EB4[i].visible) {
                        D_80086EB4[i].selected = 0;
                    } else {
                        selected = D_80086EB4[i].id;
                    }
                }
            }
        }
        if (!loaded) {
            release_menu_page();
        } else if (!selected) {
            for (i = 0; i < D_80086EB8; i++) {
                if (D_80086EB4[i].enabled && D_80086EB4[i].visible) {
                    D_80086EB4[i].selected = 1;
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
