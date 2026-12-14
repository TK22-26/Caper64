#include "room_pak.h"

PakOption *visible_pak_option(s32 id)
{
    return find_pak_option(id, D_80086EB4, D_80086EB8, PAK_VISIBLE);
}
