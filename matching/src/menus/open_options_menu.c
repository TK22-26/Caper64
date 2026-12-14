#include "room_pak.h"
#include "sound_source.h"

extern s32 play_sound_effect(SoundActor *actor, s32 effect, s32 option, u32 scale);

void open_options_menu(void)
{
    play_sound_effect(NULL, 206, 0, 0x1000);
    run_menu_pages(0);
}
