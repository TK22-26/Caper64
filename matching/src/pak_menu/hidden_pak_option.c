#include "room_pak.h"

PakOption *hidden_pak_option(s32 id)
{
    return find_pak_option(id, gMenuOptions, gMenuOptionCount, PAK_HIDDEN);
}
