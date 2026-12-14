#include "geometry.h"

void initialize_spline_cursor(SplineCursor *cursor, Spline *path, s32 index, f32 t,
                              s32 direction, s32 repeat, f32 speed, s32 pitch, s32 yaw)
{
    Float3 ahead;
    f32 length, next;

    cursor->spline = path;
    cursor->segment = index;
    cursor->direction = direction;
    cursor->repeat = repeat;
    cursor->speed = speed;
    length = spline_length_float(path, index);
    cursor->parameter = t;
    if (direction > 0) {
        cursor->step = speed / length;
    } else {
        cursor->step = -speed / length;
    }
    sample_cubic_spline(path, index, cursor->parameter, &cursor->previous);
    next = direction > 0 ? cursor->parameter + 0.05f : cursor->parameter - 0.05f;
    sample_cubic_spline(path, index, next, &ahead);

    /* Reflect a point just ahead to seed the first heading calculation. */
    cursor->previous.x -= ahead.x - cursor->previous.x;
    cursor->previous.y -= ahead.y - cursor->previous.y;
    cursor->previous.z -= ahead.z - cursor->previous.z;
    cursor->yaw = yaw;
    cursor->pitch = pitch;
}
