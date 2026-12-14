#include "room_pak.h"

PakOption *visible_pak_option(s32 id)
{
    return find_pak_option(id, gMenuOptions, gMenuOptionCount, PAK_VISIBLE);
}
