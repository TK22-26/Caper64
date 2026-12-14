#include "room_cinema.h"
#include "room_lighting.h"
#include "sound_source.h"

void set_cutscene_camera(CutsceneDirector *director, RoomShot *shot)
{
    u8 rgb[4];

    update_listener_position(&shot->eye);
    oriented_camera_pose_q12(&director->state.camera, &shot->eye, &shot->target, &shot->up);
    change_clip_planes(shot->fieldOfView, shot->nearClip, shot->farClip, gRoomViewport);

    gBackgroundRed = shot->background[0];
    gBackgroundGreen = shot->background[1];
    gBackgroundBlue = shot->background[2];
    gFogStart = (shot->fogRange * gFogStartScale) >> 12;
    gFogEnd = shot->fogDistance;

    tint_cutscene_color(gLightScale, shot->fog, rgb);
    gEnvironmentRed = rgb[0];
    gEnvironmentGreen = rgb[1];
    gEnvironmentBlue = rgb[2];

    tint_cutscene_color(gLightScale, shot->ambient, rgb);
    SET_LIGHT_COLOR(gSceneLighting.ambient, rgb);

    tint_cutscene_color(gLightScale, shot->color[0], rgb);
    SET_LIGHT_COLOR(gSceneLighting.lights[0].color, rgb);
    SET_LIGHT_DIRECTION(gSceneLighting.lights[0], shot->direction[0]);

    tint_cutscene_color(gLightScale, shot->color[1], rgb);
    SET_LIGHT_COLOR(gSceneLighting.lights[1].color, rgb);
    SET_LIGHT_DIRECTION(gSceneLighting.lights[1], shot->direction[1]);

    tint_cutscene_color(gLightScale, shot->color[2], rgb);
    SET_LIGHT_COLOR(gSceneLighting.lights[2].color, rgb);
    SET_LIGHT_DIRECTION(gSceneLighting.lights[2], shot->direction[2]);
}
