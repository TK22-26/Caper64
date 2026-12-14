#include "game_dialogue.h"
#include "room_actions.h"
#include "room_approach.h"
#include "room_catch.h"
#include "room_inventory.h"
#include "room_motion.h"

extern RoomActor *D_800BBA70[];
extern RoomBlock D_80086630[];
extern s32 D_80086DDC[];
extern s32 D_800B2FCC, D_800B3298, D_800BB004, D_800BB0A0;
extern s32 D_800BFB98, D_800C06C4;
extern char D_800B2FD8[], D_800BB2B0[], D_800BB878[][16];
extern ScreenSprite *D_800BB9E4;
extern TextAlign D_800BFB8C;
extern RoomTextDirectory *D_800C02CC, *D_800C06BC;
extern RoomPad D_800BFB50, D_800BAFC0;
extern u8 D_800BB6F8, D_800BB0A4, D_800B2FF4, D_800BB0F0;
extern u8 D_800B7968, D_800C0BA1, D_800B5871, D_800B5870;
extern u8 D_800B5954, D_800C0958, D_800C08C0, D_800C06B0;

s32 item_held(const char *name);
s32 item_spent(const char *name);
s32 item_absent(const char *name);
s32 selected_item_matches(const char *name);
RoomFloor *player_floor(RoomPlayer *player);
s32 player_pace(RoomPlayer *player);
s32 player_action(RoomPlayer *player);
s32 player_can_take_hit(RoomPlayer *player);
s32 music_count_handle(s32 handle);
RoomActor *find_actors_by_name(const char *name);
RoomActor *find_actors_by_id(s32 id);
SoundSource *create_fixed_sound(s32 effect);
SoundSource *create_actor_sound(SoundActor *actor, s32 effect);
s32 random_below(s32 limit);
void animation_seek_frame(void **joints, RoomClip *clip, u32 frame);
void object_update_motion(RoomActor *actor);
void object_set_update(RoomActor *actor, RoomUpdate update);
void hit_player(RoomPlayer *player, s32 delta, s32 cooldown);
void player_start_pickup(RoomPlayer *player, RoomActor *item);
void consume_item(const char *name);
void reset_item(const char *name);
MeshRecord52 *find_mesh_record_52(MeshIndex *index, const char *name);
void *resource_allocate_high(u32 bytes);
void resource_rom_transfer(u32 offset, void *dest, u32 size);
void defer_music_start(void *data, s32 *destination);
void object_pause_group(RoomActor *except, s32 group);
s32 start_catch_round(RoomActor *player, const char *camera, const char *leftName,
                      const char *rightName, const char *lowName, const char *highName,
                      const char *throwerName, s32 song);
s32 start_chase_course(RoomActor *actor, s32 mode);
void lock_player(RoomPlayer *player);
void unlock_player(RoomPlayer *player);
MeshRecord108 *find_mesh_record_108(MeshIndex *index, const char *name);
void set_player_camera(RoomPlayer *player, RoomShot *shot);
void refresh_player_lighting(RoomPlayer *player);
RoomScriptActor *create_script_actor(RoomSpawn *spawn);
void *resource_load_secondary(void *archive, const char *name);
void node_detach(RoomNode *node);
void node_destroy(RoomNode *node);
void release_inventory_buffers(void);
s32 load_inventory(s32 count, ItemName *names, const u8 *initial);
void separate_from_walls(void *navigation, Triangle *current, Vector3 *point,
                         Vector3 *out, s32 range);
void player_start_cue(RoomPlayer *player, s32 ticks);
void node_attach_child(RoomActor *owner, RoomNode *parent, RoomNode *node);
/* Each handler advances pc explicitly. Failed tests skip a count of four-byte
 * words measured from the current opcode, including its inline operands. */
#define SBYTE(offset) (((s8 *)pc)[offset])
#define BYTE(offset) ((u8)SBYTE(offset))
#define SHORT(offset) (*(s16 *)(pc + (offset)))
#define COORD(offset) (*(const s16 *)(pc + (offset)))
#define USHORT(offset) (*(u16 *)(pc + (offset)))
#define WORD(offset) (*(s32 *)(pc + (offset)))
#define NAME(offset) ((const char *)(pc + (offset)))
#define JUMP_BYTES (BYTE(1) * 4)
#define TEST(condition, size) { \
    skip = JUMP_BYTES; \
    if (condition) { \
        pc += size; \
    } else { \
        pc += skip; \
    } \
}

#define FLAG_TEST(condition) { \
    s32 byte = SBYTE(2); \
    s32 mask = BYTE(3); \
    skip = JUMP_BYTES; \
    if (state && (condition)) { \
        pc += skip; \
    } else { \
        pc += 4; \
    } \
}

#define TEST_ITEM_GROUP(status) { \
    u16 *group = (u16 *)(pc + 2); \
    u8 *item = D_800B595C; \
    s32 end; \
    s32 matches = 1; \
    skip = JUMP_BYTES; \
    end = D_800B3310 + (s32)item; \
    while (matches) { \
        if ((s32)item >= end) { \
            break; \
        } \
        if ((*item & 0xF0) == *group) { \
            matches &= -((*item & 15) == (status)); \
        } \
        item++; \
    } \
    if (matches) { \
        pc += 4; \
    } else { \
        pc += skip; \
    } \
}

#define TEST_DISTANCE(flat, comparison) { \
    RoomPoint player, actor; \
    skip = JUMP_BYTES; \
    if (body && !body->hidden) { \
        if (flat) { \
            player.x = D_800BBA80->actor.position.x; \
            player.y = 0; \
            player.z = D_800BBA80->actor.position.z; \
            actor.x = body->position.x; \
            actor.y = 0; \
            actor.z = body->position.z; \
        } else { \
            player.x = D_800BBA80->actor.position.x; \
            player.y = D_800BBA80->actor.position.y; \
            player.z = D_800BBA80->actor.position.z; \
            actor.x = body->position.x; \
            actor.y = body->position.y; \
            actor.z = body->position.z; \
        } \
        if (distance_int3(&player, &actor) comparison SHORT(2)) { \
            pc += 4; \
        } else { \
            pc += skip; \
        } \
    } else { \
        pc += skip; \
    } \
}

#define TEST_FACING(from, to) { \
    RoomPoint local; \
    Basis matrix; \
    s32 heading, halfAngle; \
    skip = JUMP_BYTES; \
    if (body) { \
        local.x = 0; \
        local.y = (from)->angles.y; \
        local.z = 0; \
        euler_rotation_q12(&local, &matrix); \
        local.x = (to)->position.x - (from)->position.x; \
        local.y = 0; \
        local.z = (to)->position.z - (from)->position.z; \
        transform_transposed_q12(&matrix, &local, &local); \
        heading = heading_integer(0, 0, -local.z, local.x) & 0xFFF; \
        halfAngle = SHORT(2) / 2; \
        if (heading < halfAngle || heading > (-halfAngle & 0xFFF)) { \
            pc += 4; \
        } else { \
            pc += skip; \
        } \
    } else { \
        pc += skip; \
    } \
}

#define RESET_MOTION() { \
    state->path.spline = NULL; \
    state->mode = 0; \
    state->floorId = 0; \
}

#define REBUILD(actor) { \
    (actor)->transformValid = 0; \
    object_build_transforms(actor); \
    object_update_motion(actor); \
    (actor)->motionValid = 0; \
    object_update_motion(actor); \
}

#define PLACE_AT_MARKER(actor, point) { \
    (actor)->position = (point)->position; \
    (actor)->angles = (point)->angles; \
    (actor)->scale = (point)->scale; \
    REBUILD(actor); \
}

#define SAMPLE_PATH(path) { \
    s32 index = USHORT(2); \
    f32 t = (f32)index / 256.0; \
    index = SBYTE(1); \
    if (index == -1) { \
        index = (path)->count - 1; \
        if (!((path)->flags & 1)) { \
            index = (path)->count - 3; \
        } \
    } else if (index == -2) { \
        if (!((path)->flags & 1)) { \
            index = random_below((path)->count - 3) + 1; \
        } else { \
            index = random_below((path)->count - 1); \
        } \
    } else if (!((path)->flags & 1)) { \
        if (++index >= (path)->count) { \
            index = 1; \
        } \
    } \
    initialize_spline_cursor(&cursor, path, index, t, 1, 0, 0.1f, 0, 1); \
    spline_position_and_angles(&cursor, &position, &angles); \
}

#define PLACE_ON_PATH(actor) { \
    (actor)->angles.y = angles.y; \
    (actor)->position.x = position.x; \
    (actor)->position.y = position.y; \
    (actor)->position.z = position.z; \
    REBUILD(actor); \
}

#define STOP_MUSIC() { \
    if (D_800BFB80) { \
        retire_music_buffer(D_800BFB80, D_800B3280, 0); \
        D_800BFB80 = NULL; \
        D_800B3280 = 0; \
        D_800BBB10 = -1; \
    } \
}

#define FADE_COLOR() { \
    duration = SHORT(2); \
    D_800B2E44 = duration; \
    D_800BAFE0 = BYTE(5); \
    D_800C0BA2 = BYTE(6); \
    D_800BB16C = BYTE(7); \
}

s32 execute_event_script(const u8 *pc, RoomActor *body, RoomScriptState *state,
                         s32 trigger, s32 direction, s32 value, RoomActor *other) {
    s32 result, done;
    s32 skip;

    if (state && state->resumePending) {
        pc = state->resume;
        state->resumePending = 0;
    }
    result = 0;
    done = 0;
    do {
        switch (BYTE(0)) {
            case 0x00:
                done = 1;
                break;
            case 0x01:
                result = SBYTE(1);
                done = 1;
                break;
            case 0x02:
                skip = JUMP_BYTES;
                pc += skip;
                break;

            /* Flags and signed variables in the episode, actor and room. */
            case 0x03: {
                s32 byte, mask;
                skip = JUMP_BYTES;
                byte = SBYTE(2);
                mask = BYTE(3);
                if (!(mask & D_800948EC[byte])) {
                    pc += skip;
                } else {
                    pc += 4;
                }
                break;
            }
            case 0x04: {
                s32 byte, mask;
                skip = JUMP_BYTES;
                byte = SBYTE(2);
                mask = BYTE(3);
                if (mask & D_800948EC[byte]) {
                    pc += skip;
                } else {
                    pc += 4;
                }
                break;
            }
            case 0x05:
                FLAG_TEST(!(mask & state->flags[byte]));
                break;
            case 0x06:
                FLAG_TEST(mask & state->flags[byte]);
                break;
            case 0x07: {
                s32 byte = SBYTE(2);
                s32 mask = BYTE(3);
                skip = JUMP_BYTES;
                if (!state) {
                    pc += 4;
                } else if (!(mask & D_800948E0[byte])) {
                    pc += skip;
                } else {
                    pc += 4;
                }
                break;
            }
            case 0x08: {
                s32 byte = SBYTE(2);
                s32 mask = BYTE(3);
                skip = JUMP_BYTES;
                if (!state) {
                    pc += 4;
                } else if (mask & D_800948E0[byte]) {
                    pc += skip;
                } else {
                    pc += 4;
                }
                break;
            }
            case 0x09:
                TEST(D_800948D4[SBYTE(2)] == SHORT(4), 8);
                break;
            case 0x0A:
                TEST(D_800948D4[SBYTE(2)] != SHORT(4), 8);
                break;
            case 0x0B:
                TEST(D_800948D4[SBYTE(2)] > SHORT(4), 8);
                break;
            case 0x0C:
                TEST(D_800948D4[SBYTE(2)] < SHORT(4), 8);
                break;
            case 0x0D:
                TEST(D_800948D4[SBYTE(2)] >= SHORT(4), 8);
                break;
            case 0x0E:
                TEST(D_800948D4[SBYTE(2)] <= SHORT(4), 8);
                break;
            case 0x0F:
                TEST(state && state->variables[SBYTE(2)] == SHORT(4), 8);
                break;
            case 0x10:
                TEST(state && state->variables[SBYTE(2)] != SHORT(4), 8);
                break;
            case 0x11:
                TEST(state && state->variables[SBYTE(2)] > SHORT(4), 8);
                break;
            case 0x12:
                TEST(state && state->variables[SBYTE(2)] < SHORT(4), 8);
                break;
            case 0x13:
                TEST(state && state->variables[SBYTE(2)] >= SHORT(4), 8);
                break;
            case 0x14:
                TEST(state && state->variables[SBYTE(2)] <= SHORT(4), 8);
                break;

            /* Input edges, distances, clips, contacts and inventory tests. */
            case 0x15:
                TEST((D_800BFB50.buttons & USHORT(2)) && !(D_800BAFC0.buttons & USHORT(2)), 4);
                break;
            case 0x16:
                TEST_DISTANCE(1, <);
                break;
            case 0x17:
                TEST_DISTANCE(1, >);
                break;
            case 0x18:
                TEST_DISTANCE(0, <);
                break;
            case 0x19:
                TEST_DISTANCE(0, >);
                break;
            case 0x1A:
                TEST(state && !state->clip, 4);
                break;
            case 0x1B: {
                s32 frame;
                skip = JUMP_BYTES;
                if (state) {
                    frame = SHORT(2);
                    if (frame == -1) {
                        if ((u32)state->frame == state->clip->frameCount - 1) {
                            pc += 4;
                        } else {
                            pc += skip;
                        }
                    } else if (state->frame == frame) {
                        pc += 4;
                    } else {
                        pc += skip;
                    }
                } else {
                    pc += skip;
                }
                break;
            }
            case 0x1C:
                TEST(trigger == 1, 4);
                break;
            case 0x1D:
                TEST(trigger == 2, 4);
                break;
            case 0x1E:
                TEST(item_held(NAME(4)), 20);
                break;
            case 0x1F:
                TEST(item_spent(NAME(4)), 20);
                break;
            case 0x20:
                TEST(item_absent(NAME(4)), 20);
                break;
            case 0x21:
                TEST(selected_item_matches(NAME(4)), 20);
                break;
            case 0x22:
                TEST(!D_800BAFF4, 4);
                break;
            case 0x23:
                TEST_FACING(&D_800BBA80->actor, body);
                break;
            case 0x24:
                TEST_FACING(body, &D_800BBA80->actor);
                break;
            case 0x25:
                TEST(state && state->completed, 4);
                break;
            case 0x26:
                TEST(direction == 1, 4);
                break;
            case 0x27:
                TEST(direction == -1, 4);
                break;
            case 0x28:
                TEST(compare_strings(D_800BB2B0, NAME(4)) == 0, 20);
                break;
            case 0x29:
                TEST(compare_strings(D_800C0DD8, NAME(4)) == 0, 20);
                break;
            case 0x2A:
                TEST(value == USHORT(2), 20);
                break;
            case 0x2B: {
                u16 floor = USHORT(2);
                TEST(player_floor(D_800BBA80)->id == floor, 20);
                break;
            }
            case 0x2C:
                TEST(player_pace(D_800BBA80) == 1, 4);
                break;
            case 0x2D:
                TEST(player_pace(D_800BBA80) == 2, 4);
                break;
            case 0x2E:
                TEST((u32)(player_pace(D_800BBA80) - 1) < 2, 4);
                break;
            case 0x2F:
                TEST_ITEM_GROUP(ITEM_ABSENT);
                break;
            case 0x30:
                TEST_ITEM_GROUP(ITEM_HELD);
                break;
            case 0x31:
                TEST_ITEM_GROUP(ITEM_SPENT);
                break;
            case 0x32:
                TEST(D_800C0BA4 >= 0 && (D_800B595C[D_800C0BA4] & 0xF0) == USHORT(2), 4);
                break;
            case 0x33:
                TEST(D_800C0BA4 >= 0, 4);
                break;
            case 0x34:
                TEST(player_action(D_800BBA80) == PLAYER_HOLD, 4);
                break;
            case 0x35:
                TEST(player_can_take_hit(D_800BBA80), 4);
                break;
            case 0x36:
                TEST(D_800BBB10 != SBYTE(2), 4);
                break;
            case 0x37:
                TEST(D_800BAFF4 == SBYTE(2), 4);
                break;
            case 0x38:
                TEST(!D_800BFB80 || !music_count_handle(D_800B3280), 4);
                break;
            case 0x39:
                TEST(!D_800B2E44, 4);
                break;
            case 0x3A:
                TEST(D_80086DDC[SBYTE(2)], 4);
                break;

            /* Episode and actor variables. */
            case 0x3B:
                D_800948EC[SBYTE(2)] |= BYTE(3);
                pc += 4;
                break;
            case 0x3C:
                D_800948EC[SBYTE(2)] &= BYTE(3);
                pc += 4;
                break;
            case 0x3D:
                D_800948EC[SBYTE(2)] ^= BYTE(3);
                pc += 4;
                break;
            case 0x3E:
                if (state) {
                    state->flags[SBYTE(2)] |= BYTE(3);
                }
                pc += 4;
                break;
            case 0x3F:
                if (state) {
                    state->flags[SBYTE(2)] &= BYTE(3);
                }
                pc += 4;
                break;
            case 0x40:
                if (state) {
                    state->flags[SBYTE(2)] ^= BYTE(3);
                }
                pc += 4;
                break;
            case 0x41:
                if (state) {
                    s32 mask = BYTE(3);
                    s32 byte = SBYTE(2);
                    D_800948E0[byte] |= mask;
                }
                pc += 4;
                break;
            case 0x42:
                if (state) {
                    s32 mask = BYTE(3);
                    s32 byte = SBYTE(2);
                    D_800948E0[byte] &= mask;
                }
                pc += 4;
                break;
            case 0x43:
                if (state) {
                    s32 mask = BYTE(3);
                    s32 byte = SBYTE(2);
                    D_800948E0[byte] ^= mask;
                }
                pc += 4;
                break;
            case 0x44:
                D_800948D4[SBYTE(1)] = SHORT(2);
                pc += 4;
                break;
            case 0x45:
                D_800948D4[SBYTE(1)] += SHORT(2);
                pc += 4;
                break;
            case 0x46:
                if (state) {
                    state->variables[SBYTE(1)] = SHORT(2);
                }
                pc += 4;
                break;
            case 0x47:
                if (state) {
                    state->variables[SBYTE(1)] += SHORT(2);
                }
                pc += 4;
                break;

            /* Actor lifetime, visibility and sound. */
            case 0x49: {
                RoomActor *actor = find_actors_by_name(NAME(4));
                while (actor) {
                    RoomActor *next;
                    if (actor == body) {
                        done = 1;
                    }
                    next = actor->match;
                    object_destroy(actor);
                    actor = next;
                }
                pc += 20;
                break;
            }
            case 0x48:
                if (body) {
                    object_destroy(body);
                    done = 1;
                }
                pc += 4;
                break;
            case 0x4A:
                if (body) {
                    body->hidden = 1;
                }
                pc += 4;
                break;
            case 0x4B: {
                RoomActor *actor = find_actors_by_name(NAME(4));
                while (actor) {
                    actor->hidden = 1;
                    actor = actor->match;
                }
                pc += 20;
                break;
            }
            case 0x4C:
                if (body) {
                    body->hidden = 0;
                }
                pc += 4;
                break;
            case 0x4D: {
                RoomActor *actor = find_actors_by_name(NAME(4));
                while (actor) {
                    actor->hidden = 0;
                    actor = actor->match;
                }
                pc += 20;
                break;
            }
            case 0x4E:
                if (body && state) {
                    node_set_tree_flag(state->joints[SBYTE(1)], 0);
                }
                pc += 4;
                break;
            case 0x4F:
                if (body && state) {
                    node_set_tree_flag(state->joints[SBYTE(1)], 1);
                }
                pc += 4;
                break;
            case 0x50:
                play_sound_effect(body, SHORT(2), 0, 4096);
                pc += 4;
                break;
            case 0x51:
                if (state) {
                    if (state->voice) {
                        release_sound_source(state->voice);
                        state->voice = NULL;
                    }
                    if (SBYTE(1)) {
                        state->voice = create_fixed_sound(SHORT(2));
                    } else if (body) {
                        state->voice = create_actor_sound((SoundActor *)body, SHORT(2));
                    }
                }
                pc += 4;
                break;
            case 0x52:
                if (body && state && state->voice) {
                    release_sound_source(state->voice);
                    state->voice = NULL;
                }
                pc += 4;
                break;

            /* Start a clip, stop it or seek a pose. */
            case 0x53:
                if (body && state) {
                    state->clip = resource_load_commands(D_800C0D88, NAME(4));
                    if (state->clip) {
                        RESET_MOTION();
                        state->frame = SBYTE(1);
                        state->step = SBYTE(2);
                        state->loop = SBYTE(3);
                        if (state->frame == -1) {
                            if (state->step < 0) {
                                state->frame = state->clip->frameCount - 1;
                            } else {
                                state->frame = 0;
                            }
                        } else if (state->frame == -2) {
                            state->frame = random_below(state->clip->frameCount - 1);
                        } else if (state->frame == -3) {
                            state->frame = (state->clip->frameCount - 1) / 2;
                        }
                    }
                }
                pc += 20;
                break;
            case 0x54:
                if (body && state) {
                    state->clip = NULL;
                }
                pc += 4;
                break;
            case 0x55:
                if (body && state) {
                    RoomClip *clip = resource_load_commands(D_800C0D88, NAME(4));
                    if (clip) {
                        s32 frame;
                        state->clip = NULL;
                        RESET_MOTION();
                        frame = SBYTE(1);
                        if (frame == -1) {
                            frame = clip->frameCount - 1;
                        }
                        animation_seek_frame(state->joints, clip, frame);
                        REBUILD(body);
                    }
                }
                pc += 20;
                break;

            /* Room changes, cutscenes and inventory. */
            case 0x56:
                copy_string(D_800BB2B0, D_800C0DD8);
                copy_string(D_800C0DD8, NAME(4));
                copy_string(D_800BB028, NAME(20));
                D_800BFB88 = 1;
                D_800BFDA8 = 1;
                pc += 36;
                break;
            case 0x57:
                if (state && start_named_cutscene(NAME(4))) {
                    if (body) {
                        object_set_update(body, body->update);
                    }

                    state->resume = pc + 20;
                    state->resumePending = 1;
                    done = 1;
                }
                pc += 20;
                break;
            case 0x58:
                hit_player(D_800BBA80, SBYTE(1), SHORT(2));
                pc += 4;
                break;
            case 0x59:
                if (body) {
                    object_set_update(body, body->update);
                }
                adjust_player_courage(SBYTE(1));
                pc += 4;
                break;
            case 0x5A: {
                RoomActor *item = find_actors_by_name(NAME(4));
                if (item) {
                    player_start_pickup(D_800BBA80, item);
                    if (state) {
                        state->resume = pc + 20;
                        state->resumePending = 1;
                    }
                    done = 1;
                }
                pc += 20;
                break;
            }
            case 0x5B:
                grant_item(NAME(4));
                pc += 20;
                break;
            case 0x5C:
                consume_item(NAME(4));
                pc += 20;
                break;
            case 0x5D:
                reset_item(NAME(4));
                pc += 20;
                break;
            case 0x5E:
                if (D_800C0BA4 != -1) {
                    consume_item(D_800BFB28[D_800C0BA4]);
                }
                pc += 4;
                break;

            /* Placement by marker or path. */
            case 0x5F: {
                RoomActor *actor = find_actors_by_name(NAME(4));
                if (actor) {
                    MeshRecord52 *point = find_mesh_record_52(D_800B7960, NAME(20));
                    if (point) {
                        while (actor) {
                            PLACE_AT_MARKER(actor, point);
                            actor = actor->match;
                        }
                    }
                }
                pc += 36;
                break;
            }
            case 0x60:
                if (body && state) {
                    MeshRecord52 *point = find_mesh_record_52(D_800B7960, NAME(4));
                    if (point) {
                        state->clip = NULL;
                        RESET_MOTION();
                        PLACE_AT_MARKER(body, point);
                        state->floor = NULL;
                    }
                }
                pc += 20;
                break;
            case 0x61: {
                RoomPoint angles;
                Float3 position;
                SplineCursor cursor;
                RoomActor *actor = find_actors_by_name(NAME(4));
                if (actor) {
                    Spline *path = resolve_text_key(D_800C06BC, NAME(20));
                    if (path) {
                        SAMPLE_PATH(path);
                        /* Unlike 0x5F, the original never advances to actor->match. */
                        while (actor) {
                            PLACE_ON_PATH(actor);
                        }
                    }
                }
                pc += 36;
                break;
            }
            case 0x62: {
                RoomPoint angles;
                Float3 position;
                SplineCursor cursor;
                if (body && state) {
                    Spline *path = resolve_text_key(D_800C06BC, NAME(4));
                    if (path) {
                        state->clip = NULL;
                        RESET_MOTION();
                        SAMPLE_PATH(path);
                        PLACE_ON_PATH(body);
                        state->floor = NULL;
                    }
                }
                pc += 20;
                break;
            }

            /* Music, chase sequences and camera. */
            case 0x63: {
                s32 track = SBYTE(1);
                STOP_MUSIC();
                D_800BFB80 = resource_allocate_high(
                    D_80086630[track].end - D_80086630[track].start);
                if (D_800BFB80) {
                    resource_rom_transfer(D_80086630[track].start, D_800BFB80,
                                          D_80086630[track].end - D_80086630[track].start);
                    defer_music_start(D_800BFB80, &D_800B3280);
                    D_800B3280 = 0;
                    D_800BBB10 = track;
                }
                pc += 4;
                break;
            }
            case 0x64:
                STOP_MUSIC();
                pc += 4;
                break;
            case 0x65:
                object_pause_group(NULL, 12);
                object_pause_group(NULL, 4);
                start_catch_round(&D_800BBA80->actor, NAME(4), NAME(20), NAME(36),
                                  NAME(52), NAME(68), NAME(84), SBYTE(1));
                if (state) {
                    state->resume = pc + 100;
                    state->resumePending = 1;
                }
                done = 1;
                pc += 100;
                break;
            case 0x66:
                D_800BBA80->actor.hidden = 1;
                object_pause_group(NULL, 12);
                object_pause_group(NULL, 4);
                start_chase_course(&D_800BBA80->actor, SBYTE(1));
                if (state) {
                    state->resume = pc + 4;
                    state->resumePending = 1;
                }
                done = 1;
                pc += 4;
                break;
            /* These opcodes consume only their four-byte header. */
            case 0x99:
            case 0x9A:
                pc += 4;
                break;
            case 0x67:
                result = SBYTE(1);
                pc += 4;
                break;
            case 0x68:
                lock_player(D_800BBA80);
                pc += 4;
                break;
            case 0x69:
                unlock_player(D_800BBA80);
                pc += 4;
                break;
            case 0x6A:
                pc += 4;
                save_episode_checkpoint();
                break;
            case 0x6B:
                D_800BFB88 = 1;
                D_800BFDA8 = 1;
                D_800BB9E8 = 1;
                done = 1;
                pc += 4;
                break;
            case 0x6C:
                if (body) {
                    RoomShot *camera = find_mesh_record_108(D_800B7960, NAME(4));
                    if (camera) {
                        set_player_camera(D_800BBA80, camera);
                    }
                }
                pc += 20;
                break;

            /* A fade already in progress starts from the current opacity. */
            case 0x6E: {
                s32 start, duration;
                if (D_800B2E44) {
                    start = D_800BFB68;
                    if (start != BYTE(4)) {
                        FADE_COLOR();
                    } else {
                        D_800B2E44 = 0;
                        goto fadeComplete;
                    }
                } else {
                    FADE_COLOR();
                    D_800BFB68 = BYTE(1);
                    start = BYTE(1);
                }
                D_800BB098 = ((BYTE(4) - start) * 65536) / duration;
                D_800B2FC4 = start << 16;
fadeComplete:
                pc += 8;
                break;
            }
            case 0x6D:
                pc += 8;
                break;
            case 0x6F:
                D_800BBA80->actor.hidden = 0;
                pc += 4;
                break;
            case 0x70:
                D_800BBA80->actor.hidden = 1;
                pc += 4;
                break;
            case 0x71:
                D_800B3298 = USHORT(2);
                refresh_player_lighting(D_800BBA80);
                pc += 4;
                break;
            case 0x72:
                D_800C06C4 = USHORT(2);
                refresh_player_lighting(D_800BBA80);
                pc += 4;
                break;
            case 0x73: {
                RoomSpawn spawn;
                copy_string(spawn.model, NAME(4));
                copy_string(spawn.script, NAME(20));
                spawn.angles.x = 0;
                spawn.angles.y = 0;
                spawn.angles.z = 0;
                spawn.scale.x = 4096;
                spawn.scale.y = 4096;
                spawn.scale.z = 4096;
                spawn.position.x = 0;
                spawn.position.y = 0;
                spawn.position.z = 0;
                create_script_actor(&spawn);
                pc += 36;
                break;
            }

            /* Follow a spline, with optional starting marker and animation. */
            case 0x74:
                if (body && state) {
                    Spline *path;
                    state->clip = resource_load_commands(D_800C0D88, NAME(28));
                    path = resolve_text_key(D_800C06BC, NAME(12));
                    if (path) {
                        MeshRecord52 *origin;
                        s32 packed, frame, index;
                        f32 speed, t;

                        origin = find_mesh_record_52(D_800B7960, NAME(44));
                        if (origin) {
                            state->origin = origin->position;
                        } else {
                            state->origin.x = 0;
                            state->origin.y = 0;
                            state->origin.z = 0;
                        }

                        packed = WORD(8);
                        frame = packed >> 24;
                        if (state->clip) {
                            if (frame == -1) {
                                if (state->step < 0) {
                                    state->frame = state->clip->frameCount - 1;
                                } else {
                                    state->frame = 0;
                                }
                            } else if (frame == -2) {
                                state->frame = random_below(state->clip->frameCount - 1);
                            } else if (frame == -3) {
                                state->frame = (state->clip->frameCount - 1) / 2;
                            } else if (frame == -4) {
                                if ((u32)state->frame >= state->clip->frameCount) {
                                    state->frame = 0;
                                }
                            } else {
                                state->frame = frame;
                                if ((u32)state->frame >= state->clip->frameCount) {
                                    state->frame = 0;
                                }
                            }
                        }
                        speed = (f32)(packed & 0xFFFFFF) / 4096.0f;
                        state->step = SBYTE(6);
                        state->loop = 1;
                        index = SBYTE(7);
                        if (index < 0) {
                            t = state->path.parameter;
                        } else {
                            t = (f32)index / 128.0;
                        }
                        index = SBYTE(1);
                        if (index == -1) {
                            index = path->count - 1;
                            if (!(path->flags & 1)) {
                                index = path->count - 3;
                            }
                        } else if (index == -2) {
                            if (!(path->flags & 1)) {
                                index = random_below(path->count - 3) + 1;
                            } else {
                                index = random_below(path->count - 1);
                            }
                        } else if (index == -3) {
                            index = state->path.segment;
                        } else if (!(path->flags & 1)) {
                            if (++index >= path->count) {
                                index = 1;
                            }
                        }
                        initialize_spline_cursor(&state->path, path, index, t, SBYTE(2), SBYTE(3),
                                                 speed, SBYTE(4), SBYTE(5));
                        state->endReached = 0;
                        state->completed = 0;
                        state->floor = NULL;
                    }
                }
                pc += 60;
                break;

            /* Dialogue uses a literal key or a negative index into the saved names. */
            case 0x75: {
                const char *key = NAME(24);
                if (state) {
                    s32 portraitX, portraitY, boxX, boxY, width, height;

                    D_800B7968 = BYTE(1);
                    D_800C0BA1 = BYTE(2);
                    D_800B5871 = BYTE(3);
                    D_800B5870 = BYTE(9);
                    D_800BB6F8 = BYTE(4);
                    D_800BB0A4 = BYTE(5);
                    D_800B2FF4 = BYTE(6);
                    D_800BB0F0 = BYTE(7);
                    D_800BB01C = BYTE(8);
                    D_800BFB8C = BYTE(10);

                    portraitX = SHORT(12);
                    boxX = COORD(16);
                    portraitY = COORD(14);
                    boxY = COORD(18);
                    width = COORD(20);
                    height = COORD(22);

                    D_800BFB98 = portraitX;
                    D_800B2FCC = portraitY;
                    D_800BFB24 = boxX;
                    D_800BAFDC = boxY;
                    D_800B2FF8 = width;
                    D_800BFB90 = height;
                    if (SBYTE(24) < 0) {
                        key = D_800BB878[(u8)-SBYTE(24)];
                    }
                    D_800BB9E4 = resource_load_secondary(D_800C0D88, NAME(40));
                    D_800BB4F0 = resolve_text_key(D_800C02CC, key);
                    if (D_800BB4F0) {
                        state->resume = pc + 56;
                        state->resumePending = 1;
                        prepare_dialogue_box();
                        D_800BB014 = 3;
                        state->mode = 1;
                        object_pause_group(body, 12);
                        object_pause_group(NULL, 4);
                        done = 1;
                    }
                }
                pc += 56;
                break;
            }
            case 0x76:
                if (body && state) {
                    RoomModel *model;
                    if (state->shadow) {
                        node_detach(state->shadow);
                        node_destroy(state->shadow);
                    }
                    model = resource_load_models(D_800C0D88, NAME(8));
                    if (model && resource_populate_nodes(D_800C0D88, body, model,
                                                         &state->shadow, NULL)) {
                        state->shadowX = SHORT(2) * 4;
                        state->shadowZ = SHORT(4) * 4;
                        state->groundY = SHORT(6) * 4;
                        body->transformValid = 0;
                        object_build_transforms(body);
                        object_compute_radius(body);
                    }
                }
                pc += 24;
                break;
            case 0x77:
                if (body && state && state->shadow) {
                    node_detach(state->shadow);
                    node_destroy(state->shadow);
                    state->shadow = NULL;
                    body->transformValid = 0;
                    object_build_transforms(body);
                    object_compute_radius(body);
                }
                pc += 4;
                break;
            case 0x78:
                D_800948D4[SBYTE(1)] = random_below(SHORT(2));
                pc += 4;
                break;
            case 0x79:
                if (state) {
                    state->variables[SBYTE(1)] = random_below(SHORT(2));
                }
                pc += 4;
                break;

            /* Placement of the player and activation of an inventory list. */
            case 0x7A: {
                MeshRecord52 *point = find_mesh_record_52(D_800B7960, NAME(4));
                if (point) {
                    D_800BBA80->actor.angles = point->angles;
                    D_800BBA80->actor.scale = point->scale;
                    if (D_800BBA80->actor.moveTo) {
                        D_800BBA80->actor.moveTo(&D_800BBA80->actor, &point->position);
                    }
                    sync_player_heading(D_800BBA80);
                }
                pc += 20;
                break;
            }
            case 0x7B: {
                RoomPoint angles;
                Float3 position;
                SplineCursor cursor;
                Spline *path = resolve_text_key(D_800C06BC, NAME(4));
                if (path) {
                    RoomPoint *move;
                    RoomActor *player;
                    SAMPLE_PATH(path);
                    D_800BBA80->actor.angles.y = angles.y;
                    move = &angles;
                    move->x = position.x;
                    move->y = position.y;
                    move->z = position.z;
                    /* Slot four is the player list head, also named D_800BBA80. */
                    player = D_800BBA70[4];
                    if (player->moveTo) {
                        player->moveTo(player, move);
                    }
                    sync_player_heading(D_800BBA80);
                }
                pc += 20;
                break;
            }
            case 0x7C: {
                s32 count = SBYTE(1);
                const u8 *flags;
                release_inventory_buffers();
                flags = pc + (count * sizeof(ItemName) + 4);
                load_inventory(count, (ItemName *)(pc + 4), flags);
                pc = flags + ((count + 3U) / 4) * 4;
                break;
            }

            /* Aim for an offset from the player, then ramp up to walking speed. */
            case 0x7D: {
                RoomClip *clip;
                RoomPoint angles, target;
                Basis matrix;
                s32 turn, current, desired, delta;
                if (body && state) {
                    object_set_update(body, body->update);
                    state->floor = find_floor_triangle(D_800B2F70, &body->position);
                    if (state->floor) {
                        u16 *timing;
                        state->floorId = state->floor->id;
                        state->path.spline = NULL;
                        clip = resource_load_commands(D_800C0D88, NAME(16));
                        if (state->clip != clip) {
                            state->frame = 0;
                        }
                        state->clip = clip;
                        state->step = 1;
                        state->loop = 1;
                        state->targetDistance = USHORT(12);
                        state->targetAngle = USHORT(14);
                        state->targetStep = SBYTE(3);
                        state->turnStep = SBYTE(2);
                        state->speed = SBYTE(1);
                        state->range = WORD(4);
                        state->approach = state->range >> 20;
                        state->range = state->rangeLimit = state->range & 0xFFFFF;
                        body->angles.y &= 0xFFF;

                        angles.x = 0;
                        angles.y = state->targetAngle;
                        angles.z = 0;
                        euler_rotation_q12(&angles, &matrix);
                        target.x = 0;
                        target.y = 0;
                        target.z = state->targetDistance;
                        transform_q12(&matrix, &target, &target);
                        angles.x = 0;
                        angles.y = D_800BBA80->actor.angles.y;
                        angles.z = 0;
                        euler_rotation_q12(&angles, &matrix);
                        transform_q12(&matrix, &target, &target);
                        timing = (u16 *)(pc + 8);
                        target.x += D_800BBA80->actor.position.x;
                        target.y += D_800BBA80->actor.position.y;
                        target.z += D_800BBA80->actor.position.z;
                        turn = -heading_integer(-body->position.z, body->position.x,
                                                -target.z, target.x);
                        desired = turn & 0xFFF;
                        current = body->angles.y & 0xFFF;
                        delta = desired - current;
                        turn = delta & 0xFFF;
                        state->heading = current * 4096;
                        state->turnFrames = state->speed;
                        if (turn >= 2048) {
                            state->turnVelocity = -((4096 - turn) * 4096 / state->speed);
                        } else {
                            state->turnVelocity = turn * 4096 / state->speed;
                        }
                        state->mode = 2;
                        state->turnTimer = state->turnStep;
                        state->moveDelay = timing[0];
                        state->rampFrames = timing[1];
                        if (state->moveDelay) {
                            state->moveStage = 0;
                        } else if (state->rampFrames) {
                            state->moveStage = 1;
                            state->range = 0;
                            state->rangeStep = state->rangeLimit / state->rampFrames;
                        } else {
                            state->moveStage = 2;
                        }
                    }
                }
                pc += 32;
                break;
            }
            case 0x7E:
                if (body && state) {
                    state->clip = NULL;
                    RESET_MOTION();
                }
                pc += 4;
                break;
            case 0x7F:
                if (state) {
                    state->id = USHORT(2);
                }
                pc += 4;
                break;

            /* ID-based actor commands. The match pointer links a temporary list. */
            case 0x80: {
                RoomActor *actor = find_actors_by_id(USHORT(2));
                while (actor) {
                    RoomScriptState *script = &((RoomScriptActor *)actor)->state;
                    if (script->mode != 3) {
                        script->previousMode = script->mode;
                        script->mode = 3;
                        if (actor == body) {
                            done = 1;
                        }
                    }
                    actor = actor->match;
                }
                pc += 4;
                break;
            }
            case 0x81: {
                RoomActor *actor = find_actors_by_id(USHORT(2));
                while (actor) {
                    RoomScriptState *script = &((RoomScriptActor *)actor)->state;
                    if (script->mode == 3) {
                        script->mode = script->previousMode;
                    }
                    actor = actor->match;
                }
                pc += 4;
                break;
            }
            case 0x82: {
                RoomActor *actor = find_actors_by_id(USHORT(2));
                while (actor) {
                    actor->hidden = 0;
                    actor = actor->match;
                }
                pc += 4;
                break;
            }
            case 0x83: {
                RoomActor *actor = find_actors_by_id(USHORT(2));
                while (actor) {
                    actor->hidden = 1;
                    actor = actor->match;
                }
                pc += 4;
                break;
            }
            case 0x84: {
                RoomActor *actor = find_actors_by_id(USHORT(2));
                while (actor) {
                    RoomActor *next;
                    if (actor == body) {
                        done = 1;
                    }
                    next = actor->match;
                    object_destroy(actor);
                    actor = next;
                }
                pc += 4;
                break;
            }
            case 0x85: {
                RoomPoint movement, velocity, local;
                Basis matrix;
                RoomFloor *next, *floor;
                if (body && state) {
                    s32 distance = USHORT(2);

                    floor = player_floor(D_800BBA80);
                    body->angles = D_800BBA80->actor.angles;
                    body->position = D_800BBA80->actor.position;
                    local.x = 0;
                    local.y = body->angles.y;
                    local.z = 0;
                    if (!SBYTE(1)) {
                        local.y += 1024;
                    } else {
                        local.y -= 1024;
                    }
                    euler_rotation_q12(&local, &matrix);
                    local.x = 0;
                    local.y = 0;
                    local.z = -distance * 4096;
                    transform_wide_q12(&matrix, &local, &movement);
                    velocity = movement;
                    state->targetStep = distance;
                    move_on_triangle_mesh(D_800B2F70, floor, &next, &body->position,
                                          &movement, &velocity, distance, 0);
                    body->position.x += velocity.x / 4096;
                    body->position.z += velocity.z / 4096;
                    separate_from_walls(D_800B2F70, next, &body->position,
                                        &body->position, distance);
                    REBUILD(body);
                    state->floor = find_floor_triangle(D_800B2F70, &body->position);
                }
                pc += 4;
                break;
            }
            case 0x86:
                copy_string(D_800BB878[SBYTE(1)], NAME(4));
                pc += 20;
                break;
            case 0x87: {
                RoomActor *actor = find_actors_by_id(USHORT(2));
                while (actor) {
                    ((RoomScriptActor *)actor)->state.timer = 1;
                    actor = actor->match;
                }
                pc += 4;
                break;
            }

            /* Dialogue colors and their per-channel steps. */
            case 0x88:
                D_800BB024 = BYTE(4);
                D_800BBA1C = BYTE(5);
                D_800C0DEC = BYTE(6);
                D_800BFB84 = BYTE(7);
                D_800C0BA0 = BYTE(8);
                D_800B3398 = BYTE(9);
                D_800BAFBC = BYTE(10);
                D_800BB0B0 = BYTE(11);
                D_800BBA6C = BYTE(12);
                D_800C0E18 = BYTE(13);
                D_800B31B0 = BYTE(14);
                D_800C08C1 = BYTE(15);
                D_800B5954 = BYTE(16);
                D_800C0958 = BYTE(17);
                D_800C08C0 = BYTE(18);
                D_800C06B0 = BYTE(19);
                D_800BAFFC = D_800BBA6C;
                D_800BBA15 = D_800C0E18;
                D_800C0E08 = D_800B31B0;
                D_800B5872 = D_800C08C1;
                if (D_800BB024) {
                    D_800BAFFC++;
                }
                if (D_800BBA1C) {
                    D_800BBA15++;
                }
                if (D_800C0DEC) {
                    D_800C0E08++;
                }
                if (D_800BFB84) {
                    D_800B5872++;
                }
                pc += 20;
                break;
            case 0x89:
                player_start_cue(D_800BBA80, SHORT(2));
                if (state) {
                    if (body) {
                        object_set_update(body, body->update);
                    }
                    state->resume = pc + 4;
                    state->resumePending = 1;
                }
                done = 1;
                pc += 4;
                break;
            case 0x8A:
                D_800BFB88 = 1;
                D_800BFDA8 = 1;
                D_800BBB0C = 1;
                done = 1;
                D_800BB9D0 = SBYTE(1);
                pc += 4;
                break;
            case 0x8B:
                if (state) {
                    state->floorId = SBYTE(1);
                }
                pc += 4;
                break;
            case 0x8C:
                if (state && state->shadow) {
                    node_detach(state->shadow);
                    node_attach_child(body, state->joints[SHORT(2)], state->shadow);
                    body->transformValid = 0;
                    object_build_transforms(body);
                    object_compute_radius(body);
                }
                pc += 4;
                break;
            case 0x8D:
                if (body) {
                    RoomPoint toward;
                    toward.x = D_800BBA80->actor.position.x - body->position.x;
                    toward.y = 0;
                    toward.z = D_800BBA80->actor.position.z - body->position.z;
                    body->angles.y = heading_integer(0, 0, -toward.z, toward.x);
                    REBUILD(body);
                }
                pc += 4;
                break;
            case 0x8E:
                if (state) {
                    state->pitch = USHORT(2);
                }
                pc += 4;
                break;
            case 0x8F:
                if (state) {
                    state->collision = SBYTE(1);
                }
                pc += 4;
                break;

            /* Approach either the player or the actor that triggered the event. */
            case 0x90:
                if (body && state) {
                    start_actor_approach((ApproachCommand *)pc, body, state, &D_800BBA80->actor);
                }
                pc += 24;
                break;
            case 0x91:
                if (body && state) {
                    start_actor_approach((ApproachCommand *)pc, body, state, other);
                }
                pc += 24;
                break;
            case 0x92:
                copy_string(D_800BB2B0, D_800C0DD8);
                copy_string(D_800C0DD8, NAME(4));
                copy_string(D_800BB028, NAME(20));
                pc += 36;
                break;
            case 0x93:
                D_800BB0A0 = SHORT(2);
                copy_string(D_800B2FD8, NAME(4));
                D_800B2E40 = resource_load_secondary(D_800C0D88, NAME(4));
                pc += 20;
                break;
            case 0x94:
                if (body && state) {
                    s32 track = SBYTE(1);
                    if (state->song) {
                        retire_music_buffer(state->song, state->songHandle, 0);
                        state->song = NULL;
                    }
                    state->song = resource_allocate_high(
                        D_80086630[track].end - D_80086630[track].start);
                    if (state->song) {
                        resource_rom_transfer(D_80086630[track].start, state->song,
                                              D_80086630[track].end - D_80086630[track].start);
                        state->songHandle = music_start_song(state->song);
                    }
                }
                pc += 4;
                break;
            case 0x95:
                body->angles.x += SHORT(2);
                body->angles.y += SHORT(4);
                body->angles.z += SHORT(6);
                body->transformValid = 0;
                pc += 8;
                break;
            case 0x96:
                body->position.x += SHORT(2);
                body->position.y += SHORT(4);
                body->position.z += SHORT(6);
                body->transformValid = 0;
                state->floor = NULL;
                pc += 8;
                break;
            case 0x97:
                D_800BB004 = 1;
                D_800BB0B4 = 0;
                D_800BFB88 = 1;
                D_800BBB0C = 1;
                D_800BB0E8 = 1;
                pc += 4;
                break;
            case 0x98:
                if (body && state) {
                    state->brightness = (random_below(8) << 7) + 3071;
                    state->pulseStep = 128;
                    body->brightness = state->brightness;
                }
                pc += 4;
                break;
            case 0x9B:
                pc += SBYTE(1) + 4;
                break;
        }
    } while (!done);
    return result;
}
