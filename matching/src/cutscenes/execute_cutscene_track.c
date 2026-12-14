#include "room_cinema.h"
#include "room_actions.h"
#include "room_inventory.h"
#include "room_lighting.h"
#include "room_motion.h"
#include "heap.h"

enum TrackCommand {
    COMMAND_END = 0,
    COMMAND_HOLD = 1,
    COMMAND_PLAY_CLIP = 2,
    COMMAND_SET_POSE = 3,
    COMMAND_PLAY_EFFECT = 4,
    COMMAND_SET_CAMERA = 5,
    COMMAND_PLACE_AT_POINT = 6,
    COMMAND_SYNC = 7,
    COMMAND_WALK_TO_POINT = 8,
    COMMAND_ROTATE = 9,
    COMMAND_FADE = 10,
    COMMAND_SHOW = 11,
    COMMAND_HIDE = 12,
    COMMAND_RESTORE_CAMERA = 13,
    COMMAND_ZOOM = 14,
    COMMAND_DIALOGUE = 15,
    COMMAND_LIST_CLUES = 16,
    COMMAND_FOLLOW_PATH = 17,
    COMMAND_SAMPLE_PATH = 18,
    COMMAND_SET_SHADOW = 19,
    COMMAND_LIGHT_SCALE = 20,
    COMMAND_FOG_SCALE = 21,
    COMMAND_COPY_PLAYER = 22,
    COMMAND_SHOW_USED_ITEM = 23,
    COMMAND_SHOW_NAMED_ITEM = 24,
    COMMAND_PLACE_PLAYER = 25,
    COMMAND_PLACE_ACTORS = 26,
    COMMAND_CLEAR_JOINT_FLAG = 27,
    COMMAND_SET_JOINT_FLAG = 28,
    COMMAND_CONTROLLER = 29,
    COMMAND_ATTACH_SHADOW = 30,
    COMMAND_MOVE_PLAYER = 31,
    COMMAND_MOVE_ACTORS = 32,
    COMMAND_SOUND_BANK = 33,
    COMMAND_SOUND_PITCH = 34,
    COMMAND_COPY_ACTOR = 35,
    COMMAND_PLAY_MUSIC = 36,
    COMMAND_SET_BACKGROUND = 37,
    COMMAND_LOOP_CLIP = 38
};

typedef struct {
    u32 start, end;
} SongEntry;

extern RoomActor *D_800BBA70[];
#define PLAYER_ACTOR (D_800BBA70[4])
extern void *D_800B7960, *D_800B344C;
extern RoomTextDirectory *D_800C02CC, *D_800C06BC;
extern SongEntry D_80086630[];
extern void *D_800BFB80;
extern s32 D_800B3280;
extern s32 D_800B2FC4, D_800BB098, D_800BB0A0;
extern u8 D_800BFB68, D_800BB16C, D_800C0BA2, D_800BAFE0;
extern u8 D_800B7968, D_800C0BA1, D_800B5871, D_800B5870;
extern u8 D_800BB6F8, D_800BB0A4, D_800B2FF4, D_800BB0F0;
extern s32 D_800BFB8C, D_800BB01C, D_800B2FCC, D_800BFB24;
extern s32 D_800BAFDC, D_800B2FF8, D_800BFB98, D_800BFB90;
extern char D_800BB878[][16], D_80094900[], *D_800BB4F0;
extern const char D_80093430[];
extern ScreenSprite *D_800BB9E4, *D_800B2E40;

s32 random_below(s32 limit);
RoomShot *find_mesh_record_108(void *mesh, const char *name);
MeshRecord52 *find_mesh_record_52(void *mesh, const char *name);
RoomActor *find_actors_by_name(const char *name);
void set_cutscene_camera(CutsceneDirector *director, RoomShot *shot);
void restore_cutscene_camera(CutsceneDirector *director);
CutsceneActor *find_cutscene_actors(const char *name);
CutsceneActor *create_cutscene_item(const char *name);
void *resource_load_secondary(void *archive, const char *name);
void prepare_dialogue_box(void);
char *append_string(char *destination, const char *source);
void node_set_tree_flag(RoomNode *node, s32 enabled);
void node_detach(RoomNode *node);
void node_destroy(RoomNode *node);
void node_attach_child(RoomActor *owner, RoomNode *parent, RoomNode *node);
void object_update_motion(RoomActor *actor);
void controller_post_command(s32 port, u32 command, void *buffer, u32 size);
void retire_music_buffer(void *song, s32 handle, s32 fade);
void defer_music_start(void *song, s32 *handle);
void resource_rom_transfer(u32 offset, void *dest, u32 size);

/* The first byte selects the command. The remaining fields depend on the
 * opcode. A negative leading character selects an entry in the name table. */
#define BYTE(at)    (state->script[at])
#define SIGNED(at)  (((s8 *)state->script)[at])
#define SHORT(at)   (*(s16 *)(state->script + (at)))
#define USHORT(at)  (*(u16 *)(state->script + (at)))
#define LABEL(at)   ((const char *)state->script + (at))
#define READ_NAME(at) { \
    key = LABEL(at); \
    if (SIGNED(at) < 0) { \
        key = D_800BB878[-SIGNED(at)]; \
    } \
}

#define PLAY_CLIP(repeat, nextPhase) { \
    if (state->phase != TRACK_SKIP) { \
        READ_NAME(4); \
        state->clip = resource_load_commands(D_800C0D88, key); \
        if (state->clip) { \
            u8 *cmd = state->script; \
            state->speed = (s8)cmd[1]; \
            state->frame = *(s16 *)(cmd + 2); \
            state->loop = repeat; \
            if (state->frame == -1) { \
                if (state->speed < 0) { \
                    state->frame = state->clip->frameCount - 1; \
                } else { \
                    state->frame = 0; \
                } \
            } else if (state->frame == -2) { \
                state->frame = random_below(state->clip->frameCount - 1); \
            } else if (state->frame == -3) { \
                state->frame = (state->clip->frameCount - 1) / 2; \
            } \
            actor->transformValid = 0; \
            state->phase = nextPhase; \
        } else { \
            state->phase = TRACK_READY; \
        } \
        paused = 1; \
    } \
    state->script += 20; \
}

#define FADE_TO(running) { \
    D_800B2E44 = (s8)fade[2]; \
    D_800BAFE0 = BYTE(5); \
    D_800C0BA2 = BYTE(6); \
    D_800BB16C = BYTE(7); \
    if (running) { \
        value = D_800BFB68; \
    } else { \
        D_800BFB68 = BYTE(1); \
        value = BYTE(1); \
    } \
    D_800BB098 = ((BYTE(4) - value) << 16) / D_800B2E44; \
    D_800B2FC4 = value << 16; \
}

#define OPEN_DIALOG(text) { \
    u8 *style = state->script; \
    s16 *layout; \
    D_800B7968 = style[1]; \
    D_800C0BA1 = style[2]; \
    D_800B5871 = style[3]; \
    D_800B5870 = style[9]; \
    D_800BB6F8 = style[4]; \
    D_800BB0A4 = style[5]; \
    D_800B2FF4 = style[6]; \
    D_800BB0F0 = style[7]; \
    D_800BB01C = style[8]; \
    D_800BFB8C = style[10]; \
    layout = (s16 *)(state->script + 12); \
    D_800BFB98 = layout[0]; \
    D_800B2FCC = layout[1]; \
    D_800BFB24 = layout[2]; \
    D_800BAFDC = layout[3]; \
    D_800B2FF8 = layout[4]; \
    D_800BFB90 = layout[5]; \
    name = (char *)LABEL(24); \
    if (SIGNED(24) < 0) { \
        name = D_800BB878[(u8)-SIGNED(24)]; \
    } \
    D_800BB9E4 = resource_load_secondary(D_800C0D88, LABEL(40)); \
    text = resolve_text_key(D_800C02CC, name); \
}

/* Open splines reserve boundary control points. Commands use -1 for the
 * last point and -2 for a randomly selected point. */
#define PATH_POINT(index) { \
    if ((index) == -1) { \
        (index) = path->count - 1; \
        if (!(path->flags & 1)) { \
            (index) -= 2; \
        } \
    } else if ((index) == -2) { \
        if (!(path->flags & 1)) { \
            (index) = random_below(path->count - 2) + 1; \
        } else { \
            (index) = random_below(path->count); \
        } \
    } else if (!(path->flags & 1)) { \
        (index)++; \
        if ((index) >= path->count) { \
            (index) = 1; \
        } \
    } \
}

/* Move the item from its giver to a point in front of the active camera,
 * then continue in the item phase for six frames. */
#define SHOW_ITEM(name) { \
    RoomPoint target; \
    state->giver = find_cutscene_actors(LABEL(4)); \
    if (state->giver) { \
        state->recipient = find_cutscene_actors(LABEL(20)); \
        if (state->recipient) { \
            state->item = create_cutscene_item(name); \
            if (state->item) { \
                D_800B5878 = name; \
                state->item->actor.position.x = state->giver->actor.position.x; \
                state->item->actor.position.y = state->giver->actor.position.y + \
                                                (u32)state->giver->actor.size / 2; \
                state->item->actor.position.z = state->giver->actor.position.z; \
                target.x = 0; \
                target.y = 0; \
                target.z = -(D_800BB7F0[0].nearClip + state->item->actor.size); \
                transform_q12(D_800C02C8[0], &target, &target); \
                target.x += ((Basis *)D_800C02C8[0])->row[3][0] / 4096; \
                target.y += ((Basis *)D_800C02C8[0])->row[3][1] / 4096; \
                target.z += ((Basis *)D_800C02C8[0])->row[3][2] / 4096; \
                state->itemStep.x = ((target.x - state->item->actor.position.x) << 12) / 6; \
                state->itemStep.y = ((target.y - state->item->actor.position.y) << 12) / 6; \
                state->itemStep.z = ((target.z - state->item->actor.position.z) << 12) / 6; \
                state->action = 2; \
                state->itemFrames = 6; \
                state->phase = TRACK_ITEM; \
                paused = 1; \
            } \
        } \
    } \
}

void execute_cutscene_track(RoomActor *actor, CutsceneState *state)
{
    s32 paused = 0;
    const char *key;
    char *name;
    /* Fade levels, animation frames and path fractions share one script operand. */
    s32 value;
    RoomPoint direction;
    Basis matrix;
    RoomPoint angles;
    Float3 skipped, sampled;

    /* Every valid command advances by its record size. As in the original,
     * an unknown opcode leaves the cursor in place. */
    do {
        switch (BYTE(0)) {
        case COMMAND_END:
            state->phase = TRACK_DONE;
            paused = 1;
            state->script += 4;
            break;
        case COMMAND_HOLD:
            if (state->phase != TRACK_SKIP) {
                state->counter = SHORT(2);
                state->phase = TRACK_HOLD;
                paused = 1;
            }
            state->script += 4;
            break;
        case COMMAND_PLAY_CLIP:
            PLAY_CLIP(0, TRACK_PLAY);
            break;
        case COMMAND_SET_POSE:
            if (state->phase != TRACK_SKIP) {
                RoomClip *clip;
                READ_NAME(4);
                clip = resource_load_commands(D_800C0D88, key);
                if (clip) {
                    s32 frame = SIGNED(1);
                    if (frame == -1) {
                        frame = clip->frameCount - 1;
                    }
                    animation_seek_frame(state->joints, clip, frame);
                    actor->transformValid = 0;
                }
            }
            state->script += 20;
            break;
        case COMMAND_PLAY_EFFECT:
            if (state->phase != TRACK_SKIP) {
                state->sound = (void *)play_sound_effect(actor, SHORT(2), 0, 4096);
                if (state->sound && SIGNED(1)) {
                    state->phase = TRACK_AUDIO;
                    paused = 1;
                }
            }
            state->script += 4;
            break;
        case COMMAND_SET_CAMERA:
            if (state->phase != TRACK_SKIP) {
                RoomShot *shot;
                READ_NAME(4);
                shot = find_mesh_record_108(D_800B7960, key);
                if (shot) {
                    set_cutscene_camera(state->director, shot);
                }
            }
            state->script += 20;
            break;
        case COMMAND_PLACE_AT_POINT: {
            MeshRecord52 *point;
            READ_NAME(4);
            point = find_mesh_record_52(D_800B7960, key);
            if (point) {
                actor->position = point->position;
                actor->angles = point->angles;
                actor->scale = point->scale;
                actor->transformValid = 0;
            }
            state->script += 20;
            break;
        }
        case COMMAND_SYNC:
            if (state->phase != TRACK_SKIP) {
                state->phase = TRACK_SYNC;
                paused = 1;
            }
            state->script += 4;
            break;
        case COMMAND_WALK_TO_POINT:
            if (state->phase != TRACK_SKIP) {
                MeshRecord52 *point;
                state->clip = resource_load_commands(D_800C0D88, LABEL(8));
                if (state->clip && (point = find_mesh_record_52(D_800B7960, LABEL(24)))) {
                    s32 *cmd = (s32 *)state->script;
                    s32 distance, frames, speed;

                    state->fixedPosition.x = actor->position.x << 12;
                    state->fixedPosition.y = actor->position.y << 12;
                    state->fixedPosition.z = actor->position.z << 12;
                    state->speed = 1;
                    state->frame = 0;
                    state->loop = 1;
                    actor->transformValid = 0;
                    distance = distance_int3(&actor->position, &point->position) << 12;
                    frames = distance / cmd[1];
                    speed = distance / frames;
                    state->walkFrames = frames;

                    direction.x = 0;
                    direction.y = actor->angles.y =
                        -heading_integer(-actor->position.z, actor->position.x,
                                         -point->position.z, point->position.x);
                    direction.z = 0;
                    euler_rotation_q12(&direction, &matrix);
                    direction.x = 0;
                    direction.y = 0;
                    direction.z = -speed;
                    transform_wide_q12(&matrix, &direction, &actor->velocity);
                    state->phase = TRACK_WALK;
                    paused = 1;
                } else {
                    state->phase = TRACK_READY;
                }
            }
            state->script += 40;
            break;
        case COMMAND_ROTATE: {
            s16 *rotate = (s16 *)state->script;
            actor->angles.x += rotate[1];
            actor->angles.y += rotate[2];
            actor->angles.z += rotate[3];
            actor->transformValid = 0;
            state->script += 8;
            break;
        }
        case COMMAND_FADE:
            if (state->phase != TRACK_SKIP) {
                u8 *fade = state->script;
                if (D_800B2E44) {
                    if (D_800BFB68 != fade[4]) {
                        FADE_TO(1);
                    } else {
                        D_800B2E44 = 0;
                    }
                } else {
                    FADE_TO(0);
                }
                if (SIGNED(3)) {
                    state->phase = TRACK_FADE;
                    paused = 1;
                }
            }
            state->script += 8;
            break;
        case COMMAND_SHOW:
            actor->hidden = 0;
            state->script += 4;
            break;
        case COMMAND_HIDE:
            actor->hidden = 1;
            state->script += 4;
            break;
        case COMMAND_RESTORE_CAMERA:
            restore_cutscene_camera(state->director);
            state->script += 4;
            break;
        case COMMAND_ZOOM: {
            u8 *zoom = state->script;
            if (state->phase != TRACK_SKIP) {
                state->zoomFrames = zoom[1];
                state->zoomStep = zoom[2];
                state->zoomStep = ((state->zoomStep - D_800BB7F0[0].height) << 16) /
                                  state->zoomFrames;
                state->viewHeight = D_800BB7F0[0].height << 16;
                state->phase = TRACK_ZOOM;
            } else {
                initialize_perspective(D_800BB7F0[0].fieldOfView, 320 * 4096 / 240,
                                       D_800BB7F0[0].nearClip, D_800BB7F0[0].farClip,
                                       480, 240, 0, 0, D_800BB7F0);
            }
            paused = 1;
            state->script += 4;
            break;
        }
        case COMMAND_DIALOGUE:
            if (state->phase != TRACK_SKIP) {
                OPEN_DIALOG(D_800BB4F0);
                if (D_800BB4F0) {
                    prepare_dialogue_box();
                    state->phase = TRACK_DIALOG;
                    D_800BB014 = 3;
                    paused = 1;
                }
            }
            state->script += 56;
            break;
        case COMMAND_LIST_CLUES:
            if (state->phase != TRACK_SKIP) {
                s32 i, any;

                OPEN_DIALOG(name);
                if (name) {
                    copy_string(D_80094900, name);
                    append_string(D_80094900, D_80093430);
                    any = 0;
                    for (i = 0; i < D_800B3310; i++) {
                        u8 item = D_800B595C[i];
                        if (((item & 0xF0) == 0x20 || (item & 0xF0) == 0x30) &&
                            (item & 0x0F) == ITEM_SPENT) {
                            name = resolve_text_key(D_800B344C, D_800BFB28[i]);
                            if (name) {
                                append_string(D_80094900, name);
                                append_string(D_80094900, D_80093430);
                                any = 1;
                            }
                        }
                    }
                    if (any) {
                        D_800BB4F0 = D_80094900;
                        prepare_dialogue_box();
                        state->phase = TRACK_DIALOG;
                        D_800BB014 = 3;
                        paused = 1;
                    }
                }
            }
            state->script += 56;
            break;
        case COMMAND_FOLLOW_PATH: {
            Spline *path;

            state->clip = resource_load_commands(D_800C0D88, LABEL(32));
            path = resolve_text_key(D_800C06BC, LABEL(16));
            if (path) {
                MeshRecord52 *point = find_mesh_record_52(D_800B7960, LABEL(48));
                u32 *rate;
                u16 *parameters;
                s32 first;
                f32 progress, step;
                u8 *cmd;

                if (point) {
                    state->origin = point->position;
                } else {
                    state->origin.x = 0;
                    state->origin.y = 0;
                    state->origin.z = 0;
                }
                /* The rate is 20.12 fixed point. Position within a segment
                 * is encoded in 1/256 units for this command. */
                rate = (u32 *)(state->script + 12);
                state->endReached = 0;
                state->finishPath = 0;
                state->speed = SIGNED(6);
                value = SIGNED(7);
                if (state->clip) {
                    if (value == -1) {
                        if (state->speed < 0) {
                            state->frame = state->clip->frameCount - 1;
                        } else {
                            state->frame = 0;
                        }
                    } else if (value == -2) {
                        state->frame = random_below(state->clip->frameCount - 1);
                    } else if (value == -3) {
                        state->frame = (state->clip->frameCount - 1) / 2;
                    } else if (value == -4) {
                        if ((u32)state->frame >= state->clip->frameCount) {
                            state->frame = 0;
                        }
                    } else {
                        state->frame = value;
                        if ((u32)state->frame >= state->clip->frameCount) {
                            state->frame = 0;
                        }
                    }
                }
                first = SIGNED(1);
                state->loop = 1;
                cmd = state->script;
                parameters = (u16 *)(cmd + 8);
                value = parameters[0];
                progress = (f32)value / 256.0;
                state->lastPoint = (s8)cmd[2];
                value = parameters[1];
                state->lastParameter = (f32)value / 256.0;
                PATH_POINT(first);
                PATH_POINT(state->lastPoint);
                step = (f32)*rate / 4096.0f;
                if (state->phase != TRACK_SKIP) {
                    initialize_spline_cursor(&state->path, path, first, progress,
                                             SIGNED(3), 0, step, SIGNED(4), SIGNED(5));
                    state->phase = TRACK_PATH;
                    paused = 1;
                } else {
                    if (!(path->flags & 1) && state->lastPoint >= path->count - 2) {
                        state->lastPoint = path->count - 3;
                    }
                    initialize_spline_cursor(&state->path, path, state->lastPoint,
                                             state->lastParameter, SIGNED(3), 0, step,
                                             SIGNED(4), SIGNED(5));
                    spline_position_and_angles(&state->path, &skipped, &angles);
                    if (state->path.yaw) {
                        actor->angles.y = angles.y;
                    }
                    if (state->path.pitch) {
                        state->model->angles.x = angles.x;
                    }
                    actor->position.x = (s32)skipped.x + state->origin.x;
                    actor->position.y = (s32)skipped.y + state->origin.y;
                    actor->position.z = (s32)skipped.z + state->origin.z;
                    actor->transformValid = 0;
                }
            }
            state->script += 64;
            break;
        }
        case COMMAND_SAMPLE_PATH: {
            Spline *path;
            READ_NAME(4);
            path = resolve_text_key(D_800C06BC, key);
            if (path) {
                u8 *cmd = state->script;
                f32 progress = (f32)cmd[3] / 128.0;
                s32 index = (s8)cmd[1];
                s32 yaw, pitch;

                PATH_POINT(index);
                yaw = SIGNED(2) >> 4;
                pitch = BYTE(2) & 15;
                if (pitch & 8) {
                    pitch = -1;
                }
                initialize_spline_cursor(&state->path, path, index, progress,
                                         1, 0, 0.1f, yaw, pitch);
                spline_position_and_angles(&state->path, &sampled, &angles);
                if (state->path.yaw) {
                    actor->angles.y = angles.y;
                }
                if (state->path.pitch) {
                    state->model->angles.x = angles.x;
                }
                actor->position.x = (s32)sampled.x;
                actor->position.y = (s32)sampled.y;
                actor->position.z = (s32)sampled.z;
                actor->transformValid = 0;
                state->path.spline = NULL;
            }
            state->script += 20;
            break;
        }
        case COMMAND_SET_SHADOW:
            if (state->phase != TRACK_SKIP) {
                s16 *cmd = (s16 *)state->script;
                RoomModel *model;

                if (state->shadow) {
                    node_detach(state->shadow);
                    node_destroy(state->shadow);
                }
                model = resource_load_models(D_800C0D88, LABEL(8));
                if (model && resource_populate_nodes(D_800C0D88, actor, model,
                                                      &state->shadow, NULL)) {
                    state->shadowX = cmd[1] * 4;
                    state->shadowZ = cmd[2] * 4;
                    state->groundY = cmd[3] * 4;
                    object_compute_radius(actor);
                    update_cutscene_shadow(actor, state);
                }
            }
            state->script += 24;
            break;
        case COMMAND_LIGHT_SCALE:
            if (state->phase != TRACK_SKIP) {
                D_800B3298 = USHORT(2);
            }
            state->script += 4;
            break;
        case COMMAND_FOG_SCALE:
            if (state->phase != TRACK_SKIP) {
                D_800C06C4 = USHORT(2);
            }
            state->script += 4;
            break;
        case COMMAND_COPY_PLAYER:
            actor->position = D_800BBA80->actor.position;
            actor->angles = D_800BBA80->actor.angles;
            actor->transformValid = 0;
            state->script += 4;
            break;
        case COMMAND_SHOW_USED_ITEM:
            if (state->phase != TRACK_SKIP && D_800B796C >= 0) {
                SHOW_ITEM(D_800BFB28[D_800B796C]);
            }
            state->script += 36;
            break;
        case COMMAND_SHOW_NAMED_ITEM:
            if (state->phase != TRACK_SKIP) {
                SHOW_ITEM(LABEL(36));
            }
            state->script += 52;
            break;
        case COMMAND_PLACE_PLAYER: {
            MeshRecord52 *point = find_mesh_record_52(D_800B7960, LABEL(4));
            if (point) {
                D_800BBA80->actor.angles = point->angles;
                D_800BBA80->actor.scale = point->scale;
                if (D_800BBA80->actor.moveTo) {
                    D_800BBA80->actor.moveTo(&D_800BBA80->actor, &point->position);
                }
            }
            state->script += 20;
            break;
        }
        case COMMAND_PLACE_ACTORS: {
            MeshRecord52 *point;
            READ_NAME(20);
            point = find_mesh_record_52(D_800B7960, key);
            if (point) {
                RoomActor *other = find_actors_by_name(LABEL(4));
                while (other) {
                    if (other->moveTo) {
                        other->moveTo(other, &point->position);
                    } else {
                        other->position = point->position;
                    }
                    other->angles = point->angles;
                    other->scale = point->scale;
                    other->transformValid = 0;
                    other = other->match;
                }
            }
            state->script += 36;
            break;
        }
        case COMMAND_CLEAR_JOINT_FLAG:
            node_set_tree_flag(state->joints[SHORT(2)], 0);
            state->script += 4;
            break;
        case COMMAND_SET_JOINT_FLAG:
            node_set_tree_flag(state->joints[SHORT(2)], 1);
            state->script += 4;
            break;
        case COMMAND_CONTROLLER:
            if (state->phase != TRACK_SKIP) {
                u16 *cmd = (u16 *)state->script;
                controller_post_command(SIGNED(1), cmd[1], (void *)(u32)cmd[2], cmd[3]);
            }
            state->script += 8;
            break;
        case COMMAND_ATTACH_SHADOW:
            if (state->phase != TRACK_SKIP) {
                s16 *cmd = (s16 *)state->script;
                if (state->shadow) {
                    node_detach(state->shadow);
                    node_attach_child(actor, state->joints[cmd[1]], state->shadow);
                    object_compute_radius(actor);
                    actor->transformValid = 0;
                    object_build_transforms(actor);
                }
            }
            state->script += 4;
            break;
        case COMMAND_MOVE_PLAYER:
            PLAYER_ACTOR->angles = actor->angles;
            PLAYER_ACTOR->scale = actor->scale;
            if (PLAYER_ACTOR->moveTo) {
                PLAYER_ACTOR->moveTo(PLAYER_ACTOR, &actor->position);
            }
            /* Refresh both motion samples after an instantaneous move. */
            PLAYER_ACTOR->transformValid = 0;
            if (!PLAYER_ACTOR->transformValid) {
                object_build_transforms(PLAYER_ACTOR);
            }
            object_update_motion(PLAYER_ACTOR);
            PLAYER_ACTOR->motionValid = 0;
            object_update_motion(PLAYER_ACTOR);
            state->script += 4;
            break;
        case COMMAND_MOVE_ACTORS: {
            RoomActor *other = find_actors_by_name(LABEL(4));
            while (other) {
                if (other->moveTo) {
                    other->moveTo(other, &actor->position);
                } else {
                    other->position = actor->position;
                }
                other->angles = actor->angles;
                other->scale = actor->scale;
                other->transformValid = 0;
                object_build_transforms(other);
                object_update_motion(other);
                other->motionValid = 0;
                object_update_motion(other);
                other = other->match;
            }
            state->script += 20;
            break;
        }
        case COMMAND_SOUND_BANK:
            state->soundBank = SIGNED(1);
            state->script += 4;
            break;
        case COMMAND_SOUND_PITCH:
            state->pitch = USHORT(2);
            state->script += 4;
            break;
        case COMMAND_COPY_ACTOR: {
            RoomActor *other = find_actors_by_name(LABEL(4));
            if (other) {
                actor->position = other->position;
                actor->angles = other->angles;
                actor->scale = other->scale;
                actor->transformValid = 0;
            }
            state->script += 20;
            break;
        }
        case COMMAND_PLAY_MUSIC: {
            s32 id = SIGNED(1);
            if (D_800BFB80) {
                retire_music_buffer(D_800BFB80, D_800B3280, 0);
                D_800BFB80 = NULL;
                D_800B3280 = 0;
                D_800BBB10 = -1;
            }
            D_800BFB80 = resource_allocate_high(D_80086630[id].end - D_80086630[id].start);
            if (D_800BFB80) {
                resource_rom_transfer(D_80086630[id].start, D_800BFB80,
                                      D_80086630[id].end - D_80086630[id].start);
                defer_music_start(D_800BFB80, &D_800B3280);
                D_800B3280 = 0;
                D_800BBB10 = id;
            }
            state->script += 4;
            break;
        }
        case COMMAND_SET_BACKGROUND:
            D_800BB0A0 = SHORT(2);
            D_800B2E40 = resource_load_secondary(D_800C0D88, LABEL(4));
            state->script += 20;
            break;
        case COMMAND_LOOP_CLIP:
            PLAY_CLIP(1, TRACK_LOOP);
            break;
        }
    } while (!paused);
}
