#ifndef CAPER_SCENE_VIEW_H
#define CAPER_SCENE_VIEW_H

#include "basis.h"
#include "screen_graphics.h"

/* The last row of the transposed camera matrix holds the eye position.
 * Parts of the display code address that row directly at 0x800BB9A8. */
extern Basis D_800C0960, D_800BB978, D_800BFBA0[8];
extern ScreenViewport *D_800C0DE8;
extern u8 D_800C15D0, D_800BAFEC, D_800BB0B1;
extern s32 D_8008FF00;

void resource_identity_matrix(Basis *dest);
void set_scene_view(Basis *camera);
s32 draw_sorted_objects(void);

#endif
