#include "room_cinema.h"

void restore_cutscene_camera(CutsceneDirector *director)
{
    gActiveCamera[0] = director->state.savedCamera;
}
