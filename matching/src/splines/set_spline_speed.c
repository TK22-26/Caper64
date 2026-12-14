#include "geometry.h"

void set_spline_speed(SplineCursor *cursor, f32 speed)
{
    f32 length;

    cursor->speed = speed;
    length = spline_length_float(cursor->spline, cursor->segment);
    if (cursor->direction > 0) {
        cursor->step = speed / length;
    } else {
        cursor->step = -speed / length;
    }
}
