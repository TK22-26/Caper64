#include "sound_source.h"

extern s32 D_80084780[];
extern s32 D_80094700[];
extern void square_components(SoundPosition *point, SoundPosition *squares);
extern void transform_q12(s32 *matrix, SoundPosition *from, SoundPosition *to);
extern f32 sqrtf(f32 value);

s32 spatialize_sound(SoundPosition *ear, SoundPosition *point, s32 *volume, s32 *pan, s32 *distance) {
    SoundPosition unit, delta, squares;
    s32 length;
    s32 balance;
    s32 audible = 0;

    *volume = 0;
    *pan = 128;
    *distance = 0;
    delta.x = point->x - ear->x;
    if ((delta.x < 0 ? -delta.x : delta.x) < 8192) {
        delta.z = point->z - ear->z;
        if ((delta.z < 0 ? -delta.z : delta.z) < 8192) {
            delta.y = point->y - ear->y;
            if ((delta.y < 0 ? -delta.y : delta.y) < 8192) {
                square_components(&delta, &squares);
                length = squares.x + squares.y + squares.z;
                if (length < 8192 * 8192) {
                    length = sqrtf(length);
                    *distance = length;
                    if (!length) {
                        balance = 128;
                    } else {
                        unit.x = delta.x * 64 / length;
                        unit.y = delta.y * 64 / length;
                        unit.z = delta.z * 64 / length;
                        transform_q12(D_80094700, &unit, &delta);
                        balance = delta.x + 128;
                    }
                    if (length < 0) {
                        length = 0;
                    }
                    if (length > 8192) {
                        length = 8192;
                    }
                    *volume = D_80084780[length >> 6];
                    *pan = balance;
                    audible = 1;
                }
            }
        }
    }
    return audible;
}
