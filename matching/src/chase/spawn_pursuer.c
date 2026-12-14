#include "riders.h"

MeshRecord52 *find_mesh_record_52(MeshIndex *index, const char *name);
void node_set_tree_flag(RoomNode *node, s32 enabled);

Pursuer *spawn_pursuer(void) {
    MeshRecord52 *point;
    RoomModel *model;
    PursuitState *ride;
    /* On missing course data the original returns the incoming value of s0. */
    Pursuer *pursuer;

    point = find_mesh_record_52(D_800B2F70, D_80095560->pursuerPoint);
    if (!point) {
        goto done;
    }
    model = resource_load_models(D_800C0D88, D_80095560->pursuerModel);
    if (!model) {
        goto done;
    }
    pursuer = object_create(D_800BBB18, 16, tick_pursuer, pursuer_contact, NULL, NULL,
                            sizeof(PursuitState) + sizeof(void *) * model->jointCount);
    if (!pursuer) {
        goto done;
    }
    ride = &pursuer->state;
    if (!resource_populate_nodes(D_800C0D88, &pursuer->actor, model, ride->joints, NULL)) {
        goto done;
    }
    ride->run = resource_load_commands(D_800C0D88, D_80095560->run);
    if (!ride->run) {
        goto done;
    }
    ride->other = resource_load_commands(D_800C0D88, D_80095560->extra);
    if (!ride->other) {
        goto done;
    }
    ride->strike = resource_load_commands(D_800C0D88, D_80095560->strike);
    if (!ride->strike) {
        goto done;
    }

    initialize_spline_cursor(&D_800955C8, D_80095564, D_80095560->pursuerSegment,
                             D_80095560->pursuerTime, 1, 1, 80.0f, 0, 0);
    pursuer->actor.position = point->position;
    pursuer->actor.angles = point->angles;
    ride->floor = find_floor_triangle(D_800B2F70, &pursuer->actor.position);
    if (ride->floor) {
        ride->cooldown = 0;
        ride->cueBase = ride->floor->id;
        if (D_80095560 == &D_80089C30) {
            node_set_tree_flag(ride->joints[27], 0);
            node_set_tree_flag(ride->joints[28], 0);
        }
        animation_apply_frame(&pursuer->actor, ride->joints, ride->run, 0, NULL);
        object_compute_radius(&pursuer->actor);
        reset_pursuer(pursuer, ride, 1);
    }
done:
    return pursuer;
}
