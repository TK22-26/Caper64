#include "riders.h"
#include "room_motion.h"

Pursuer *spawn_pursuer(void) {
    MeshRecord52 *point;
    RoomModel *model;
    PursuitState *ride;
    /* On missing course data the original returns the incoming value of s0. */
    Pursuer *pursuer;

    point = find_mesh_record_52(gRoomMesh, gChaseCourse->pursuerPoint);
    if (!point) {
        goto done;
    }
    model = resource_load_models(gResourceCatalog, gChaseCourse->pursuerModel);
    if (!model) {
        goto done;
    }
    pursuer = object_create(gRoomActorList, 16, tick_pursuer, pursuer_contact, NULL, NULL,
                            sizeof(PursuitState) + sizeof(void *) * model->jointCount);
    if (!pursuer) {
        goto done;
    }
    ride = &pursuer->state;
    if (!resource_populate_nodes(gResourceCatalog, &pursuer->actor, model, ride->joints, NULL)) {
        goto done;
    }
    ride->run = resource_load_commands(gResourceCatalog, gChaseCourse->run);
    if (!ride->run) {
        goto done;
    }
    ride->other = resource_load_commands(gResourceCatalog, gChaseCourse->extra);
    if (!ride->other) {
        goto done;
    }
    ride->strike = resource_load_commands(gResourceCatalog, gChaseCourse->strike);
    if (!ride->strike) {
        goto done;
    }

    initialize_spline_cursor(&gPursuerPath, gChaseSpline, gChaseCourse->pursuerSegment,
                             gChaseCourse->pursuerTime, 1, 1, 80.0f, 0, 0);
    pursuer->actor.position = point->position;
    pursuer->actor.angles = point->angles;
    ride->floor = find_floor_triangle(gRoomMesh, &pursuer->actor.position);
    if (ride->floor) {
        ride->cooldown = 0;
        ride->cueBase = ride->floor->id;
        if (gChaseCourse == &gChaseCourse0) {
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
