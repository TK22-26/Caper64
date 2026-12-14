#include "game_dialogue.h"

extern char D_80093088[], D_80093094[], D_800930A0[];
extern void *resource_load_secondary(void *catalog, char *name);

void prepare_dialogue_box(void) {
    u32 remaining, offset, count;
    s32 *offsets, *lengths;
    f32 scale;

    remaining = string_length(D_800BB4F0);
    D_800C0268 = 0;
    D_800B3868 = D_800BFB24;
    D_800BB9B8 = D_800BAFDC;
    offset = 0;
    if (remaining != 0) {
        s32 *lines = D_800BB4F8;
        lengths = &lines[LINE_LENGTH];
        offsets = &lines[LINE_OFFSET];

        do {
            count = count_leading_spaces(D_800BB4F0 + offset, remaining);
            offset += count;
            remaining -= count;
            count = measure_line_break(&D_80085704, D_800BB4F0 + offset, remaining,
                                       D_800B2FF8 - 2 * D_800BB01C);
            *offsets = offset;
            *lengths = count;
            lengths += LINE_WORDS;
            offsets += LINE_WORDS;
            D_800C0268++;
            offset += count;
            remaining -= count;
        } while (remaining != 0);
    }

    D_800BAFD8 = resource_load_secondary(D_800C0D88, D_80093088);
    D_800BAF7C = resource_load_secondary(D_800C0D88, D_80093094);
    D_800C06B8 = resource_load_secondary(D_800C0D88, D_800930A0);
    D_800C0E14 = 0;
    D_800BB9D4 = (D_800BFB90 - 2 * D_800BB01C) / (D_80085704.ascent + D_80085704.descent);
    D_800C2BD8 = D_800BFB90;
    if (D_800BB9D4 >= D_800C0268) {
        D_800BFB90 = D_800C0268 * (D_80085704.ascent + D_80085704.descent) + 2 * D_800BB01C;
    }

    D_800BFB90 += D_800BAFD8->height + (D_800BAFD8->height >> 1);
    scale = D_800B2FF8 / 60.0f;
    D_800BFB24 -= (s32)(2.0f * scale);
    scale = 1.0f / scale;
    D_800BFB74 = (s32)(scale * 1024.0f);
    scale = D_800BFB90 / 55.0f;
    D_800BAFDC -= (s32)(2.0f * scale);
    scale = 1.0f / scale;
    D_800BB9DC = (s32)(scale * 1024.0f);
    if (D_800BB4C8) {
        D_800B3290 = D_800BB9D4 * 20 + 30;
    }
}
