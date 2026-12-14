#include "room_pak.h"
#include "room_runtime.h"
#include "screen_text.h"

extern void *gSystemFontTexture, *gGameFontTexture, *gCreditsFontTexture;
extern char gSystemFontTextureKey[], gGameFontTextureKey[], gCreditsFontTextureKey[], gPakFontTextureKey[];

s32 bind_font_textures(void) {
    gSystemFontTexture = resource_load_secondary(gResourceCatalog, gSystemFontTextureKey);
    if (gSystemFontTexture != NULL) {
        gGameFontTexture = resource_load_secondary(gResourceCatalog, gGameFontTextureKey);
        if (gGameFontTexture != NULL) {
            gCreditsFontTexture = resource_load_secondary(gResourceCatalog, gCreditsFontTextureKey);
            if (gCreditsFontTexture != NULL) {
                gPakFontTexture = resource_load_secondary(gResourceCatalog, gPakFontTextureKey);
                if (gPakFontTexture != NULL) {
                    return 1;
                }
            }
        }
    }
    return 0;
}
