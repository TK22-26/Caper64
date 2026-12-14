#include "game_dialogue.h"
#include "room_actions.h"
#include "room_approach.h"
#include "room_catch.h"
#include "room_inventory.h"
#include "room_motion.h"
#include "audio_transition.h"
#include "game_strings.h"
#include "riders.h"
#include "sequence/playback.h"

extern RoomBlock gSongTable[];
extern s32 gButtonCodeFlags[];
extern s32 gDialogueSpriteY, gLightScale, gCreditsRequested, gHorizonOffset;
extern s32 gDialogueSpriteX, gFogStartScale;
extern char gHorizonName[], gPreviousRoomName[], gScriptNames[][16];
extern ScreenSprite *gDialogueSprite;
extern TextAlign gDialogueAlign;
extern RoomTextDirectory *gSharedTextDirectory, *gEpisodePaths;
extern RoomPad gPad, gPrevPad;
extern u8 gDialogueFrameRed, gDialogueFrameGreen, gDialogueFrameBlue, gDialogueFrameAlpha;
extern u8 gDialogueRed, gDialogueGreen, gDialogueBlue, gDialogueAlpha;
extern u8 gHudSpriteRed, gHudSpriteGreen, gHudSpriteBlue, gHudSpriteAlpha;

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
    u8 *item = gInventoryFlags; \
    s32 end; \
    s32 matches = 1; \
    skip = JUMP_BYTES; \
    end = gInventoryCount + (s32)item; \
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
            player.x = gPlayer->actor.position.x; \
            player.y = 0; \
            player.z = gPlayer->actor.position.z; \
            actor.x = body->position.x; \
            actor.y = 0; \
            actor.z = body->position.z; \
        } else { \
            player.x = gPlayer->actor.position.x; \
            player.y = gPlayer->actor.position.y; \
            player.z = gPlayer->actor.position.z; \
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
    (actor)->transformsReady = 0; \
    object_build_transforms(actor); \
    object_update_motion(actor); \
    (actor)->motionReady = 0; \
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
    if (gSongData) { \
        retire_music_buffer(gSongData, gSongHandle, 0); \
        gSongData = NULL; \
        gSongHandle = 0; \
        gScriptMusicTrack = -1; \
    } \
}

#define FADE_COLOR() { \
    duration = SHORT(2); \
    gFadeFramesLeft = duration; \
    gFadeRed = BYTE(5); \
    gFadeGreen = BYTE(6); \
    gFadeBlue = BYTE(7); \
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
                if (!(mask & gScriptFlags[byte])) {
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
                if (mask & gScriptFlags[byte]) {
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
                } else if (!(mask & gEpisodeFlags[byte])) {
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
                } else if (mask & gEpisodeFlags[byte]) {
                    pc += skip;
                } else {
                    pc += 4;
                }
                break;
            }
            case 0x09:
                TEST(gScriptVariables[SBYTE(2)] == SHORT(4), 8);
                break;
            case 0x0A:
                TEST(gScriptVariables[SBYTE(2)] != SHORT(4), 8);
                break;
            case 0x0B:
                TEST(gScriptVariables[SBYTE(2)] > SHORT(4), 8);
                break;
            case 0x0C:
                TEST(gScriptVariables[SBYTE(2)] < SHORT(4), 8);
                break;
            case 0x0D:
                TEST(gScriptVariables[SBYTE(2)] >= SHORT(4), 8);
                break;
            case 0x0E:
                TEST(gScriptVariables[SBYTE(2)] <= SHORT(4), 8);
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
                TEST((gPad.buttons & USHORT(2)) && !(gPrevPad.buttons & USHORT(2)), 4);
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
                TEST(!gPlayerCourage, 4);
                break;
            case 0x23:
                TEST_FACING(&gPlayer->actor, body);
                break;
            case 0x24:
                TEST_FACING(body, &gPlayer->actor);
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
                TEST(compare_strings(gPreviousRoomName, NAME(4)) == 0, 20);
                break;
            case 0x29:
                TEST(compare_strings(gRoomName, NAME(4)) == 0, 20);
                break;
            case 0x2A:
                TEST(value == USHORT(2), 20);
                break;
            case 0x2B: {
                u16 floor = USHORT(2);
                TEST(player_floor(gPlayer)->id == floor, 20);
                break;
            }
            case 0x2C:
                TEST(player_pace(gPlayer) == 1, 4);
                break;
            case 0x2D:
                TEST(player_pace(gPlayer) == 2, 4);
                break;
            case 0x2E:
                TEST((u32)(player_pace(gPlayer) - 1) < 2, 4);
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
                TEST(gSelectedItemId >= 0 && (gInventoryFlags[gSelectedItemId] & 0xF0) == USHORT(2), 4);
                break;
            case 0x33:
                TEST(gSelectedItemId >= 0, 4);
                break;
            case 0x34:
                TEST(player_action(gPlayer) == PLAYER_HOLD, 4);
                break;
            case 0x35:
                TEST(player_can_take_hit(gPlayer), 4);
                break;
            case 0x36:
                TEST(gScriptMusicTrack != SBYTE(2), 4);
                break;
            case 0x37:
                TEST(gPlayerCourage == SBYTE(2), 4);
                break;
            case 0x38:
                TEST(!gSongData || !music_count_handle(gSongHandle), 4);
                break;
            case 0x39:
                TEST(!gFadeFramesLeft, 4);
                break;
            case 0x3A:
                TEST(gButtonCodeFlags[SBYTE(2)], 4);
                break;

            /* Episode and actor variables. */
            case 0x3B:
                gScriptFlags[SBYTE(2)] |= BYTE(3);
                pc += 4;
                break;
            case 0x3C:
                gScriptFlags[SBYTE(2)] &= BYTE(3);
                pc += 4;
                break;
            case 0x3D:
                gScriptFlags[SBYTE(2)] ^= BYTE(3);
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
                    gEpisodeFlags[byte] |= mask;
                }
                pc += 4;
                break;
            case 0x42:
                if (state) {
                    s32 mask = BYTE(3);
                    s32 byte = SBYTE(2);
                    gEpisodeFlags[byte] &= mask;
                }
                pc += 4;
                break;
            case 0x43:
                if (state) {
                    s32 mask = BYTE(3);
                    s32 byte = SBYTE(2);
                    gEpisodeFlags[byte] ^= mask;
                }
                pc += 4;
                break;
            case 0x44:
                gScriptVariables[SBYTE(1)] = SHORT(2);
                pc += 4;
                break;
            case 0x45:
                gScriptVariables[SBYTE(1)] += SHORT(2);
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
                    next = actor->matchNext;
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
                    actor = actor->matchNext;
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
                    actor = actor->matchNext;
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
                    state->clip = resource_load_commands(gResourceCatalog, NAME(4));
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
                    RoomClip *clip = resource_load_commands(gResourceCatalog, NAME(4));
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
                copy_string(gPreviousRoomName, gRoomName);
                copy_string(gRoomName, NAME(4));
                copy_string(gEntranceName, NAME(20));
                gExitRoom = 1;
                gStopObjectUpdates = 1;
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
                hit_player(gPlayer, SBYTE(1), SHORT(2));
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
                    player_start_pickup(gPlayer, item);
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
                if (gSelectedItemId != -1) {
                    consume_item(gInventoryItemNames[gSelectedItemId]);
                }
                pc += 4;
                break;

            /* Placement by marker or path. */
            case 0x5F: {
                RoomActor *actor = find_actors_by_name(NAME(4));
                if (actor) {
                    MeshRecord52 *point = find_mesh_record_52(gActiveMesh, NAME(20));
                    if (point) {
                        while (actor) {
                            PLACE_AT_MARKER(actor, point);
                            actor = actor->matchNext;
                        }
                    }
                }
                pc += 36;
                break;
            }
            case 0x60:
                if (body && state) {
                    MeshRecord52 *point = find_mesh_record_52(gActiveMesh, NAME(4));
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
                    Spline *path = resolve_text_key(gEpisodePaths, NAME(20));
                    if (path) {
                        SAMPLE_PATH(path);
                        /* Unlike 0x5F, the original never advances to actor->matchNext. */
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
                    Spline *path = resolve_text_key(gEpisodePaths, NAME(4));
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
                gSongData = resource_allocate_high(
                    gSongTable[track].end - gSongTable[track].start);
                if (gSongData) {
                    resource_rom_transfer(gSongTable[track].start, gSongData,
                                          gSongTable[track].end - gSongTable[track].start);
                    defer_music_start(gSongData, &gSongHandle);
                    gSongHandle = 0;
                    gScriptMusicTrack = track;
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
                start_catch_round(&gPlayer->actor, NAME(4), NAME(20), NAME(36),
                                  NAME(52), NAME(68), NAME(84), SBYTE(1));
                if (state) {
                    state->resume = pc + 100;
                    state->resumePending = 1;
                }
                done = 1;
                pc += 100;
                break;
            case 0x66:
                gPlayer->actor.hidden = 1;
                object_pause_group(NULL, 12);
                object_pause_group(NULL, 4);
                start_chase_course(&gPlayer->actor, SBYTE(1));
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
                lock_player(gPlayer);
                pc += 4;
                break;
            case 0x69:
                unlock_player(gPlayer);
                pc += 4;
                break;
            case 0x6A:
                pc += 4;
                save_episode_checkpoint();
                break;
            case 0x6B:
                gExitRoom = 1;
                gStopObjectUpdates = 1;
                gRestoreCheckpoint = 1;
                done = 1;
                pc += 4;
                break;
            case 0x6C:
                if (body) {
                    RoomShot *camera = find_mesh_record_108(gActiveMesh, NAME(4));
                    if (camera) {
                        set_player_camera(gPlayer, camera);
                    }
                }
                pc += 20;
                break;

            /* A fade already in progress starts from the current opacity. */
            case 0x6E: {
                s32 start, duration;
                if (gFadeFramesLeft) {
                    start = gFadeAlpha;
                    if (start != BYTE(4)) {
                        FADE_COLOR();
                    } else {
                        gFadeFramesLeft = 0;
                        goto fadeComplete;
                    }
                } else {
                    FADE_COLOR();
                    gFadeAlpha = BYTE(1);
                    start = BYTE(1);
                }
                gFadeStepQ16 = ((BYTE(4) - start) * 65536) / duration;
                gFadeAlphaQ16 = start << 16;
fadeComplete:
                pc += 8;
                break;
            }
            case 0x6D:
                pc += 8;
                break;
            case 0x6F:
                gPlayer->actor.hidden = 0;
                pc += 4;
                break;
            case 0x70:
                gPlayer->actor.hidden = 1;
                pc += 4;
                break;
            case 0x71:
                gLightScale = USHORT(2);
                refresh_player_lighting(gPlayer);
                pc += 4;
                break;
            case 0x72:
                gFogStartScale = USHORT(2);
                refresh_player_lighting(gPlayer);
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
                    state->clip = resource_load_commands(gResourceCatalog, NAME(28));
                    path = resolve_text_key(gEpisodePaths, NAME(12));
                    if (path) {
                        MeshRecord52 *origin;
                        s32 packed, frame, index;
                        f32 speed, t;

                        origin = find_mesh_record_52(gActiveMesh, NAME(44));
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

                    gDialogueRed = BYTE(1);
                    gDialogueGreen = BYTE(2);
                    gDialogueBlue = BYTE(3);
                    gDialogueAlpha = BYTE(9);
                    gDialogueFrameRed = BYTE(4);
                    gDialogueFrameGreen = BYTE(5);
                    gDialogueFrameBlue = BYTE(6);
                    gDialogueFrameAlpha = BYTE(7);
                    gDialoguePadding = BYTE(8);
                    gDialogueAlign = BYTE(10);

                    portraitX = SHORT(12);
                    boxX = COORD(16);
                    portraitY = COORD(14);
                    boxY = COORD(18);
                    width = COORD(20);
                    height = COORD(22);

                    gDialogueSpriteX = portraitX;
                    gDialogueSpriteY = portraitY;
                    gDialogueFrameX = boxX;
                    gDialogueFrameY = boxY;
                    gDialogueWidth = width;
                    gDialogueHeight = height;
                    if (SBYTE(24) < 0) {
                        key = gScriptNames[(u8)-SBYTE(24)];
                    }
                    gDialogueSprite = resource_load_secondary(gResourceCatalog, NAME(40));
                    gDialogueText = resolve_text_key(gSharedTextDirectory, key);
                    if (gDialogueText) {
                        state->resume = pc + 56;
                        state->resumePending = 1;
                        prepare_dialogue_box();
                        gHudMode = 3;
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
                    model = resource_load_models(gResourceCatalog, NAME(8));
                    if (model && resource_populate_nodes(gResourceCatalog, body, model,
                                                         &state->shadow, NULL)) {
                        state->shadowX = SHORT(2) * 4;
                        state->shadowZ = SHORT(4) * 4;
                        state->groundY = SHORT(6) * 4;
                        body->transformsReady = 0;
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
                    body->transformsReady = 0;
                    object_build_transforms(body);
                    object_compute_radius(body);
                }
                pc += 4;
                break;
            case 0x78:
                gScriptVariables[SBYTE(1)] = random_below(SHORT(2));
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
                MeshRecord52 *point = find_mesh_record_52(gActiveMesh, NAME(4));
                if (point) {
                    gPlayer->actor.angles = point->angles;
                    gPlayer->actor.scale = point->scale;
                    if (gPlayer->actor.moveTo) {
                        gPlayer->actor.moveTo(&gPlayer->actor, &point->position);
                    }
                    sync_player_heading(gPlayer);
                }
                pc += 20;
                break;
            }
            case 0x7B: {
                RoomPoint angles;
                Float3 position;
                SplineCursor cursor;
                Spline *path = resolve_text_key(gEpisodePaths, NAME(4));
                if (path) {
                    RoomPoint *move;
                    RoomActor *player;
                    SAMPLE_PATH(path);
                    gPlayer->actor.angles.y = angles.y;
                    move = &angles;
                    move->x = position.x;
                    move->y = position.y;
                    move->z = position.z;
                    /* Slot four is the player list head, also named gPlayer. */
                    player = gActorGroups[4];
                    if (player->moveTo) {
                        player->moveTo(player, move);
                    }
                    sync_player_heading(gPlayer);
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
                    state->floor = find_floor_triangle(gRoomMesh, &body->position);
                    if (state->floor) {
                        u16 *timing;
                        state->floorId = state->floor->id;
                        state->path.spline = NULL;
                        clip = resource_load_commands(gResourceCatalog, NAME(16));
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
                        angles.y = gPlayer->actor.angles.y;
                        angles.z = 0;
                        euler_rotation_q12(&angles, &matrix);
                        transform_q12(&matrix, &target, &target);
                        timing = (u16 *)(pc + 8);
                        target.x += gPlayer->actor.position.x;
                        target.y += gPlayer->actor.position.y;
                        target.z += gPlayer->actor.position.z;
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
                    actor = actor->matchNext;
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
                    actor = actor->matchNext;
                }
                pc += 4;
                break;
            }
            case 0x82: {
                RoomActor *actor = find_actors_by_id(USHORT(2));
                while (actor) {
                    actor->hidden = 0;
                    actor = actor->matchNext;
                }
                pc += 4;
                break;
            }
            case 0x83: {
                RoomActor *actor = find_actors_by_id(USHORT(2));
                while (actor) {
                    actor->hidden = 1;
                    actor = actor->matchNext;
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
                    next = actor->matchNext;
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

                    floor = player_floor(gPlayer);
                    body->angles = gPlayer->actor.angles;
                    body->position = gPlayer->actor.position;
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
                    move_on_triangle_mesh(gRoomMesh, floor, &next, &body->position,
                                          &movement, &velocity, distance, 0);
                    body->position.x += velocity.x / 4096;
                    body->position.z += velocity.z / 4096;
                    separate_from_walls(gRoomMesh, next, &body->position,
                                        &body->position, distance);
                    REBUILD(body);
                    state->floor = find_floor_triangle(gRoomMesh, &body->position);
                }
                pc += 4;
                break;
            }
            case 0x86:
                copy_string(gScriptNames[SBYTE(1)], NAME(4));
                pc += 20;
                break;
            case 0x87: {
                RoomActor *actor = find_actors_by_id(USHORT(2));
                while (actor) {
                    ((RoomScriptActor *)actor)->state.timer = 1;
                    actor = actor->matchNext;
                }
                pc += 4;
                break;
            }

            /* Dialogue colors and their per-channel steps. */
            case 0x88:
                gCourageRedStep = BYTE(4);
                gCourageGreenStep = BYTE(5);
                gCourageBlueStep = BYTE(6);
                gCourageAlphaStep = BYTE(7);
                gCourageRedMin = BYTE(8);
                gCourageGreenMin = BYTE(9);
                gCourageBlueMin = BYTE(10);
                gCourageAlphaMin = BYTE(11);
                gCourageRedMax = BYTE(12);
                gCourageGreenMax = BYTE(13);
                gCourageBlueMax = BYTE(14);
                gCourageAlphaMax = BYTE(15);
                gHudSpriteRed = BYTE(16);
                gHudSpriteGreen = BYTE(17);
                gHudSpriteBlue = BYTE(18);
                gHudSpriteAlpha = BYTE(19);
                gCourageRed = gCourageRedMax;
                gCourageGreen = gCourageGreenMax;
                gCourageBlue = gCourageBlueMax;
                gCourageAlpha = gCourageAlphaMax;
                if (gCourageRedStep) {
                    gCourageRed++;
                }
                if (gCourageGreenStep) {
                    gCourageGreen++;
                }
                if (gCourageBlueStep) {
                    gCourageBlue++;
                }
                if (gCourageAlphaStep) {
                    gCourageAlpha++;
                }
                pc += 20;
                break;
            case 0x89:
                player_start_cue(gPlayer, SHORT(2));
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
                gExitRoom = 1;
                gStopObjectUpdates = 1;
                gExitEpisode = 1;
                done = 1;
                gEpisodeIndex = SBYTE(1);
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
                    body->transformsReady = 0;
                    object_build_transforms(body);
                    object_compute_radius(body);
                }
                pc += 4;
                break;
            case 0x8D:
                if (body) {
                    RoomPoint toward;
                    toward.x = gPlayer->actor.position.x - body->position.x;
                    toward.y = 0;
                    toward.z = gPlayer->actor.position.z - body->position.z;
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
                    start_actor_approach((ApproachCommand *)pc, body, state, &gPlayer->actor);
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
                copy_string(gPreviousRoomName, gRoomName);
                copy_string(gRoomName, NAME(4));
                copy_string(gEntranceName, NAME(20));
                pc += 36;
                break;
            case 0x93:
                gHorizonOffset = SHORT(2);
                copy_string(gHorizonName, NAME(4));
                gHorizonSprite = resource_load_secondary(gResourceCatalog, NAME(4));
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
                        gSongTable[track].end - gSongTable[track].start);
                    if (state->song) {
                        resource_rom_transfer(gSongTable[track].start, state->song,
                                              gSongTable[track].end - gSongTable[track].start);
                        state->songHandle = music_start_song(state->song);
                    }
                }
                pc += 4;
                break;
            case 0x95:
                body->angles.x += SHORT(2);
                body->angles.y += SHORT(4);
                body->angles.z += SHORT(6);
                body->transformsReady = 0;
                pc += 8;
                break;
            case 0x96:
                body->position.x += SHORT(2);
                body->position.y += SHORT(4);
                body->position.z += SHORT(6);
                body->transformsReady = 0;
                state->floor = NULL;
                pc += 8;
                break;
            case 0x97:
                gCreditsRequested = 1;
                gLoadSaveRequested = 0;
                gExitRoom = 1;
                gExitEpisode = 1;
                gReturnToTitle = 1;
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
