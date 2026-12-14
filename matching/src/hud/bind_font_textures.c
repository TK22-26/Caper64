#include "room_runtime.h"

extern void *D_80084F90, *D_80085714, *D_80085E98, *D_8008661C;
extern char D_800930DC[], D_800930E4[], D_800930F0[], D_800930F8[];
extern void *resource_load_secondary(void *catalog, char *name);

s32 bind_font_textures(void) {
    D_80084F90 = resource_load_secondary(D_800C0D88, D_800930DC);
    if (D_80084F90 != NULL) {
        D_80085714 = resource_load_secondary(D_800C0D88, D_800930E4);
        if (D_80085714 != NULL) {
            D_80085E98 = resource_load_secondary(D_800C0D88, D_800930F0);
            if (D_80085E98 != NULL) {
                D_8008661C = resource_load_secondary(D_800C0D88, D_800930F8);
                if (D_8008661C != NULL) {
                    return 1;
                }
            }
        }
    }
    return 0;
}
