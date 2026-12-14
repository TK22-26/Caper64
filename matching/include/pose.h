#ifndef CAPER_POSE_H
#define CAPER_POSE_H

#include "common.h"
#include "catalog.h"

void node_set_tree_flag(SceneNode *node, s32 enabled);

/* Variable-length record. Only a frame with all three components has
 * nine halfwords. Advance by each opcode's size, never sizeof(PoseCommand). */
typedef struct {
    u8 opcode;
    u8 node;
    union {
        s16 vector[9];
        u16 words[3];
    } data;
} PoseCommand;

#define SET_POSE(field, index) {                                            \
    nodes[cmd->node]->field.x = cmd->data.vector[(index)];                  \
    nodes[cmd->node]->field.y = cmd->data.vector[(index) + 1];              \
    nodes[cmd->node]->field.z = cmd->data.vector[(index) + 2];              \
}

#define SET_SCALE(index) {                                                  \
    nodes[cmd->node]->scale.x = cmd->data.vector[(index)] * 4;              \
    nodes[cmd->node]->scale.y = cmd->data.vector[(index) + 1] * 4;          \
    nodes[cmd->node]->scale.z = cmd->data.vector[(index) + 2] * 4;          \
}

#define ADVANCE(n) cmd = (PoseCommand *)((u8 *)cmd + (n))

/* This fallback supplies three arguments in both cartridge revisions.
 * play_sound_effect reads a fourth argument for the volume scale. Keep
 * this call sequence intact, including the unspecified value in a3. */
extern s32 play_sound_effect();
typedef void (*AnimationSound)(SceneObject *, u16);

/* Playback dispatches one frame. A seek accumulates changes from frame
 * zero and deliberately suppresses sounds from the intervening frames. */
static __inline__ void read_pose(SceneObject *actor, SceneNode **nodes, AnimationClip *clip,
                                 u32 target, AnimationSound sound, s32 seeking)
{
    FrameCommands *frame = clip->frames;
    PoseCommand *cmd;
    u32 index, frameIndex = 0;

    if (!seeking) {
        for (index = 0; index < target && index < clip->count; index++) {
            frame = (FrameCommands *)((u8 *)frame + frame->size);
        }
    }

next_frame:
    if (!seeking || frameIndex < clip->count) {
        cmd = (PoseCommand *)frame->data;
        for (index = 0; index < frame->count; index++) {
            switch (cmd->opcode) {
            case POSE_ROTATE:
                SET_POSE(rotation, 0);
                ADVANCE(8);
                break;
            case POSE_TRANSLATE:
                SET_POSE(translation, 0);
                ADVANCE(8);
                break;
            case POSE_ROTATE | POSE_TRANSLATE:
                SET_POSE(rotation, 0);
                SET_POSE(translation, 3);
                ADVANCE(14);
                break;
            case POSE_SCALE:
                SET_SCALE(0);
                ADVANCE(8);
                break;
            case POSE_ROTATE | POSE_SCALE:
                SET_POSE(rotation, 0);
                SET_SCALE(3);
                ADVANCE(14);
                break;
            case POSE_TRANSLATE | POSE_SCALE:
                SET_POSE(translation, 0);
                SET_SCALE(3);
                ADVANCE(14);
                break;
            case POSE_ROTATE | POSE_TRANSLATE | POSE_SCALE:
                SET_POSE(rotation, 0);
                SET_POSE(translation, 3);
                SET_SCALE(6);
                ADVANCE(20);
                break;
            case POSE_SOUND:
                if (!seeking) {
                    if (sound) {
                        sound(actor, cmd->data.words[0]);
                    } else {
                        play_sound_effect(actor, cmd->data.words[0], 0);
                    }
                }
                ADVANCE(4);
                break;
            case POSE_TEXTURE: {
                u32 address = ((u32)cmd->data.words[1] << 16) + cmd->data.words[2];
                nodes[cmd->node]->buffer[cmd->data.words[0]] = (void *)address;
                ADVANCE(8);
                break;
            }
            case POSE_TREE_FLAG:
                node_set_tree_flag(nodes[cmd->node], cmd->data.words[0]);
                ADVANCE(4);
                break;
            }
        }
        if (!seeking) {
            return;
        }
        frame = (FrameCommands *)((u8 *)frame + frame->size);
        if (++frameIndex <= target) {
            goto next_frame;
        }
    }
}

#undef ADVANCE
#undef SET_SCALE
#undef SET_POSE

#endif
