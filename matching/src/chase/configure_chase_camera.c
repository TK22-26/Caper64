#include "riders.h"
#include "room_lighting.h"

MeshRecord108 *find_mesh_record_108(MeshIndex *index, const char *name);

s32 configure_chase_camera(void) {
    MeshRecord108 *shot;
    s32 ready = 0;

    shot = find_mesh_record_108(D_800B7960, D_80095560->camera);
    if (shot) {
        initialize_spline_cursor(&D_80095568, D_80095564, 3, 0.0f, 1, 0, 110.0f, 0, 0);
        D_800955F8 = *shot;
        D_800B328C = D_800955F8.background[0];
        D_800C02C0 = D_800955F8.background[1];
        D_800B329C = D_800955F8.background[2];
        D_800BB000 = D_800955F8.fogRange;
        D_800B2FD0 = D_800955F8.fogDistance;
        D_800C15D0 = D_800955F8.fog[0];
        D_800BAFEC = D_800955F8.fog[1];
        D_800BB0B1 = D_800955F8.fog[2];

        SET_LIGHT_COLOR(D_800849D0.ambient, D_800955F8.ambient);
        SET_LIGHT_COLOR(D_800849D0.lights[0].color, D_800955F8.color[0]);
        SET_LIGHT_DIRECTION(D_800849D0.lights[0], D_800955F8.direction[0]);
        SET_LIGHT_COLOR(D_800849D0.lights[1].color, D_800955F8.color[1]);
        SET_LIGHT_DIRECTION(D_800849D0.lights[1], D_800955F8.direction[1]);
        SET_LIGHT_COLOR(D_800849D0.lights[2].color, D_800955F8.color[2]);
        SET_LIGHT_DIRECTION(D_800849D0.lights[2], D_800955F8.direction[2]);

        D_800C02C8[0] = &D_80095670;
        ready = 1;
    }
    return ready;
}
