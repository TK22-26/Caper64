#include "room_cinema.h"

s32 start_named_cutscene(const char *name)
{
    s32 started = 0;
    Cutscene *scene = resolve_text_key(gEpisodeText, name);

    if (scene) {
        started = create_cutscene_director(scene) != NULL;
    }
    return started;
}
