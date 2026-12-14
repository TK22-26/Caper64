#include "room_pak.h"

extern const char gPakFontKey[];
extern void *gPakFontTexture;

void load_pak_font(void)
{
    gPakFontTexture = resource_load_secondary(gResourceCatalog, gPakFontKey);
}
