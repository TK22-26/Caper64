#include "common.h"

typedef struct {
    u32 count, cursor;
    u32 *sequence;
    void (*callback)(s32 index);
} ButtonCode;

extern ButtonCode D_80086DFC[8];

void scan_button_codes(u16 *current, u16 *previous)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        u32 pressed = *current;
        u32 button = D_80086DFC[i].sequence[D_80086DFC[i].cursor];
        if ((pressed & button) && !(*previous & button)) {
            D_80086DFC[i].cursor++;
            if (D_80086DFC[i].cursor >= D_80086DFC[i].count) {
                D_80086DFC[i].cursor = 0;
                D_80086DFC[i].callback(i);
            }
        } else if (*current && !*previous) {
            D_80086DFC[i].cursor = 0;
        }
    }
}
