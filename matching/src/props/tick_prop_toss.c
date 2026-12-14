#include "geometry.h"
#include "room_catch.h"
#include "props.h"
#include "sound_source.h"

extern const char *gTossModelKeys[];
extern s32 gTossSoundIds[];

void tick_prop_toss(RoomActor *actor) {
    TossState *state = (TossState *)(actor + 1);
    FallingSetup setup;
    RoomPoint target;
    s32 height, time;

    if (!actor->parent && state->canToss && state->clip != NULL) {
        animation_apply_frame(actor, state->joints, state->clip, state->frame, NULL);
        actor->transformsReady = 0;
        state->frame++;
        if ((state->frame == 1) | (state->frame == 10)) {
            if (state->frame == 10) {
                setup.position.x = state->joints[4]->transform.row[3][0] / 4096;
                setup.position.y = state->joints[4]->transform.row[3][1] / 4096;
                setup.position.z = state->joints[4]->transform.row[3][2] / 4096;
            } else {
                setup.position.x = state->joints[5]->transform.row[3][0] / 4096;
                setup.position.y = state->joints[5]->transform.row[3][1] / 4096;
                setup.position.z = state->joints[5]->transform.row[3][2] / 4096;
            }

            target.x = state->highPoint.x - state->lowPoint.x;
            target.y = catch_target_height((Catcher *)state->catcher);
            target.z = state->highPoint.z - state->lowPoint.z;
            target.x = (u32)((f32)target.x * ((f32)(u32)random_below(4096) / 4096.0)) + state->lowPoint.x;
            target.z = (u32)((f32)target.z * ((f32)(u32)random_below(4096) / 4096.0)) + state->lowPoint.z;
            height = target.y - setup.position.y - 625;
            time = (s32)sqrtf(height >= 0 ? height : -height) + 25;
            setup.velocity.x = ((target.x - setup.position.x) << 12) / time;
            setup.velocity.y = 0x33000;
            setup.velocity.z = ((target.z - setup.position.z) << 12) / time;
            /* Retail leaves the three angle words at sp+0x24 untouched. */
            setup.model = gTossModelKeys[random_below(6)];
            spawn_falling_prop(&setup);
            play_sound_effect(actor, gTossSoundIds[random_below(6)], 0, 4096);
        }
        if (state->frame >= state->clip->frameCount) {
            state->frame = 0;
        }
    }
}
