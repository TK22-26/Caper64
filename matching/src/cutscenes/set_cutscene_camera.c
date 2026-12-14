#include "room_cinema.h"
#include "room_lighting.h"

void set_cutscene_camera(CutsceneDirector *director, RoomShot *shot)
{
    u8 rgb[4];

    update_listener_position(&shot->eye);
    oriented_camera_pose_q12(&director->state.camera, &shot->eye, &shot->target, &shot->up);
    change_clip_planes(shot->fieldOfView, shot->nearClip, shot->farClip, D_800BB7F0);

    D_800B328C = shot->background[0];
    D_800C02C0 = shot->background[1];
    D_800B329C = shot->background[2];
    D_800BB000 = (shot->fogRange * D_800C06C4) >> 12;
    D_800B2FD0 = shot->fogDistance;

    tint_cutscene_color(D_800B3298, shot->fog, rgb);
    D_800C15D0 = rgb[0];
    D_800BAFEC = rgb[1];
    D_800BB0B1 = rgb[2];

    tint_cutscene_color(D_800B3298, shot->ambient, rgb);
    SET_LIGHT_COLOR(D_800849D0.ambient, rgb);

    tint_cutscene_color(D_800B3298, shot->color[0], rgb);
    SET_LIGHT_COLOR(D_800849D0.lights[0].color, rgb);
    SET_LIGHT_DIRECTION(D_800849D0.lights[0], shot->direction[0]);

    tint_cutscene_color(D_800B3298, shot->color[1], rgb);
    SET_LIGHT_COLOR(D_800849D0.lights[1].color, rgb);
    SET_LIGHT_DIRECTION(D_800849D0.lights[1], shot->direction[1]);

    tint_cutscene_color(D_800B3298, shot->color[2], rgb);
    SET_LIGHT_COLOR(D_800849D0.lights[2].color, rgb);
    SET_LIGHT_DIRECTION(D_800849D0.lights[2], shot->direction[2]);
}
