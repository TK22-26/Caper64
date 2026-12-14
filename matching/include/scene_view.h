#ifndef CAPER_SCENE_VIEW_H
#define CAPER_SCENE_VIEW_H

#include "basis.h"
#include "screen_graphics.h"

/* The last row of the transposed camera matrix holds the eye position.
 * Parts of the display code address that row directly at 0x800BB9A8. */
extern Basis gCameraBasis, gViewBasis, gCameraFacingBases[8];
extern ScreenViewport *gActiveViewport;
extern u8 gEnvironmentRed, gEnvironmentGreen, gEnvironmentBlue;
extern s32 gDrawObjectEnclosures;

void resource_identity_matrix(Basis *dest);
void set_scene_view(Basis *camera);
s32 draw_sorted_objects(void);

s32 draw_game_frame(s32 frame);
void object_reset_depth_buckets(void);

void object_sort_list_a(void);
void object_sort_list_b(void);
void object_collect_near_camera(void);
void draw_game_hud(s32 frame);

#endif
