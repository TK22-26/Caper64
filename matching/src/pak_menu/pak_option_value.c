#include "room_pak.h"

s32 pak_option_value(s32 id)
{
    s32 result = 0;
    PakOption *option = visible_pak_option(id);

    if (option && option->slider > 0) {
        result = option->value;
    }
    return result;
}
