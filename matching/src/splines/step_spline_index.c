#include "geometry.h"

s32 step_spline_index(SplineCursor *cursor, s32 *index)
{
    s32 wrapped = 0;

    /* Open paths reserve their two outside points for tangent control. */
    if (!(cursor->spline->flags & 1)) {
        if (cursor->direction > 0) {
            if (++*index >= cursor->spline->count - 2) {
                wrapped = 1;
                *index = 1;
            }
        } else if (--*index < 1) {
            wrapped = 1;
            *index = cursor->spline->count - 3;
        }
    } else {
        if (cursor->direction > 0) {
            if (++*index >= cursor->spline->count) {
                wrapped = 1;
                *index = 0;
            }
        } else if (--*index < 0) {
            wrapped = 1;
            *index = cursor->spline->count - 1;
        }
    }
    return wrapped;
}
