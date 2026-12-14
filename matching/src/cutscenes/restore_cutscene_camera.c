#include "room_cinema.h"

void restore_cutscene_camera(CutsceneDirector *director)
{
    D_800C02C8[0] = director->state.savedCamera;
}
