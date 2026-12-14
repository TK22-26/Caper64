#include "common.h"
#include "catalog.h"

s32 resource_relocate_commands(ResourceCatalog *catalog, AnimationClip *animation)
{
    s32 failed = 0;
    FrameCommands *frame = animation->frames;
    u32 i, j;

    for (i = 0; !failed && i < animation->frameCount; i++) {
        u8 *command = frame->data;
        for (j = 0; !failed && j < frame->count; j++) {
            switch (*command) {
            case POSE_ROTATE | POSE_TRANSLATE:
            case POSE_ROTATE | POSE_SCALE:
            case POSE_TRANSLATE | POSE_SCALE:
                command += 14;
                break;
            case POSE_ROTATE | POSE_TRANSLATE | POSE_SCALE:
                command += 20;
                break;
            case POSE_TEXTURE: {
                /* Replace the texture's file offset with its RAM address. */
                u16 *words = (u16 *)command;
                u32 value = (words[2] << 16) + words[3];
                ResourceRecord *entry = (ResourceRecord *)((u32)catalog->secondaryRecords + value);
                value = (u32)resource_load_secondary_record(catalog, entry);
                if (value) {
                    words[2] = value >> 16;
                    words[3] = value;
                    command += 8;
                } else {
                    failed = 1;
                }
                break;
            }
            case POSE_ROTATE:
            case POSE_TRANSLATE:
            case POSE_SCALE:
                command += 8;
                break;
            case POSE_SOUND:
            case POSE_TREE_FLAG:
                command += 4;
                break;
            }
        }
        frame = (FrameCommands *)((u8 *)frame + frame->size);
    }
    return !failed;
}
