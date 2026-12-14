#include "room_pak.h"
#include "room_actors.h"
#include "sound_source.h"

s32 navigate_menu_page(s32 start, s32 direction)
{
    s32 result = 0;
    s32 id = start;
    s32 done = 0;
    PakOption *option = visible_pak_option(id);
    PakOption *current = option;

    while (!done) {
        switch (direction) {
        case 0:
            id = option->up;
            break;
        case 1:
            id = option->down;
            break;
        case 2:
            id = option->left;
            break;
        case 3:
            id = option->right;
            break;
        }
        option = visible_pak_option(id);
        if (!option) {
            option = hidden_pak_option(id);
        }
        if (!option) {
            break;
        }
        if (option->enabled && option->visible) {
            result = id;
            done = 1;
            if (option != current) {
                play_sound_effect(NULL, 0xAF, 0, 4096);
            }
        }
    }

    option = visible_pak_option(result);
    if (option && (option->flags & 4)) {
        option->timer = 10;
    }
    return result;
}
