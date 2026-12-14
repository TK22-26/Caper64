#include "geometry.h"

s32 advance_spline_cursor(SplineCursor *cursor)
{
    s32 done = 0, wrapped = 0;
    s32 index;
    f32 length, step;

    /* Convert remaining travel to the new segment's units at each crossing. */
    cursor->parameter += cursor->step;
    if (cursor->direction > 0) {
        index = cursor->segment;
        while (!done && cursor->parameter >= 1.0f) {
            wrapped |= step_spline_index(cursor, &index);
            if (wrapped && !cursor->repeat) {
                done = 1;
                if (!(cursor->spline->flags & 1)) {
                    index = cursor->spline->count - 3;
                } else {
                    index = cursor->spline->count - 1;
                }
                cursor->parameter = 1.0f;
            } else {
                length = spline_length_float(cursor->spline, index);
                step = cursor->speed / length;
                cursor->parameter = step * (cursor->parameter - 1.0f) / cursor->step;
                cursor->step = step;
            }
        }
        cursor->segment = index;
    } else {
        index = cursor->segment;
        while (!done && cursor->parameter <= 0.0f) {
            wrapped |= step_spline_index(cursor, &index);
            if (wrapped && !cursor->repeat) {
                done = 1;
                if (!(cursor->spline->flags & 1)) {
                    index = 1;
                } else {
                    index = 0;
                }
                cursor->parameter = 0.0f;
            } else {
                length = spline_length_float(cursor->spline, index);
                step = -cursor->speed / length;
                cursor->parameter = step * cursor->parameter / cursor->step + 1.0f;
                cursor->step = step;
            }
        }
        cursor->segment = index;
    }
    return wrapped;
}
