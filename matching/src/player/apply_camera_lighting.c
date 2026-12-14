#include "room_lighting.h"

void apply_camera_lighting(RoomPlayer *player, RoomShot *shot)
{
    u8 rgb[4];

    gBackgroundRed = shot->background[0];
    gBackgroundGreen = shot->background[1];
    gBackgroundBlue = shot->background[2];
    gFogStart = (shot->fogRange * gFogStartScale) >> 12;
    gFogEnd = shot->fogDistance;

    scale_camera_rgb(gLightScale, shot->fog, rgb);
    gEnvironmentRed = rgb[0];
    gEnvironmentGreen = rgb[1];
    gEnvironmentBlue = rgb[2];

    scale_camera_rgb(gLightScale, shot->ambient, rgb);
    SET_LIGHT_COLOR(gSceneLighting.ambient, rgb);

    scale_camera_rgb(gLightScale, shot->color[0], rgb);
    SET_LIGHT_COLOR(gSceneLighting.lights[0].color, rgb);
    SET_LIGHT_DIRECTION(gSceneLighting.lights[0], shot->direction[0]);

    scale_camera_rgb(gLightScale, shot->color[1], rgb);
    SET_LIGHT_COLOR(gSceneLighting.lights[1].color, rgb);
    SET_LIGHT_DIRECTION(gSceneLighting.lights[1], shot->direction[1]);

    scale_camera_rgb(gLightScale, shot->color[2], rgb);
    SET_LIGHT_COLOR(gSceneLighting.lights[2].color, rgb);
    SET_LIGHT_DIRECTION(gSceneLighting.lights[2], shot->direction[2]);
}
