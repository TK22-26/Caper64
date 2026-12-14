#include "frame_buffers.h"
#include "scene_view.h"
#include "scene_object.h"

extern void reflection_axes(void *dest, f32 eyeX, f32 eyeY, f32 eyeZ,
                            f32 atX, f32 atY, f32 atZ, f32 upX, f32 upY, f32 upZ);

#define VIEW_UNITS(position) ((f32)(position) / 4096.0)
#define MODEL_SEGMENT(number, address) \
    EMIT(0xDB060000 | (((number) * 4) & 0xFFFF), (u32)(address) & 0xFFFFFF)

void emit_model_list(SceneNode *node, void *commands) {
    s32 i;

    MODEL_SEGMENT(2, *node->segment);
    if (node->flags & 8) {
        for (i = 0; i < node->data->segmentCount; i++) {
            MODEL_SEGMENT(i + 4, node->buffer[i]);
        }
    }

    if (node->flags & 0x40) {
        reflection_axes(D_800ADC00,
                        VIEW_UNITS(D_800BB978.row[3][0]), VIEW_UNITS(D_800BB978.row[3][1]), VIEW_UNITS(D_800BB978.row[3][2]),
                        VIEW_UNITS(node->transform.row[3][0]), VIEW_UNITS(node->transform.row[3][1]), VIEW_UNITS(node->transform.row[3][2]),
                        0.0f, 1.0f, 0.0f);
        EMIT(0xDC08000A, (u32)D_800ADC00);
        EMIT(0xDC08030A, (u32)D_800ADC00 + 16);
        D_800ADC00 += 32;
    }

    PIPE_SYNC();
    EMIT(0xDE000000, PHYSICAL(commands));
}
