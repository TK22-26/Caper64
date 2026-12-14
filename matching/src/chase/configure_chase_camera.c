#include "riders.h"
#include "room_lighting.h"

s32 configure_chase_camera(void) {
    MeshRecord108 *shot;
    s32 ready = 0;

    shot = find_mesh_record_108(gActiveMesh, gChaseCourse->camera);
    if (shot) {
        initialize_spline_cursor(&gChaseCameraPath, gChaseSpline, 3, 0.0f, 1, 0, 110.0f, 0, 0);
        gChaseCamera = *shot;
        gBackgroundRed = gChaseCamera.background[0];
        gBackgroundGreen = gChaseCamera.background[1];
        gBackgroundBlue = gChaseCamera.background[2];
        gFogStart = gChaseCamera.fogRange;
        gFogEnd = gChaseCamera.fogDistance;
        gEnvironmentRed = gChaseCamera.fog[0];
        gEnvironmentGreen = gChaseCamera.fog[1];
        gEnvironmentBlue = gChaseCamera.fog[2];

        SET_LIGHT_COLOR(gSceneLighting.ambient, gChaseCamera.ambient);
        SET_LIGHT_COLOR(gSceneLighting.lights[0].color, gChaseCamera.color[0]);
        SET_LIGHT_DIRECTION(gSceneLighting.lights[0], gChaseCamera.direction[0]);
        SET_LIGHT_COLOR(gSceneLighting.lights[1].color, gChaseCamera.color[1]);
        SET_LIGHT_DIRECTION(gSceneLighting.lights[1], gChaseCamera.direction[1]);
        SET_LIGHT_COLOR(gSceneLighting.lights[2].color, gChaseCamera.color[2]);
        SET_LIGHT_DIRECTION(gSceneLighting.lights[2], gChaseCamera.direction[2]);

        gActiveCamera[0] = &gChaseView;
        ready = 1;
    }
    return ready;
}
