#include "room_catch.h"
#include "sequence/playback.h"

typedef struct {
    u32 start, end;
} CatchSong;

extern void *gActiveMesh;
extern CatchSong gSongTable[];
extern const char gCatcherModelKey[];
extern const char gCatchIdleKey[];
extern const char gCatchRightKey[];
extern const char gCatchLeftKey[];
extern const char gCatchEatBothKey[];
extern const char gCatchEatRightKey[];
extern const char gCatchEatLeftKey[];
extern const char gCatchHeadKey[];

s32 start_catch_round(RoomActor *player, const char *camera, const char *leftName,
                      const char *rightName, const char *lowName, const char *highName,
                      const char *throwerName, s32 song)
{
    CatchSettings settings;
    CatchMark *left, *right, *thrower, *low, *high;
    s32 result = 0;

    settings.camera = find_mesh_record_108(gActiveMesh, camera);
    if (settings.camera &&
        (left = find_mesh_record_52(gActiveMesh, leftName)) &&
        (right = find_mesh_record_52(gActiveMesh, rightName)) &&
        (thrower = find_mesh_record_52(gActiveMesh, throwerName)) &&
        (low = find_mesh_record_52(gActiveMesh, lowName)) &&
        (high = find_mesh_record_52(gActiveMesh, highName))) {
        settings.left = left->position;
        settings.right = right->position;
        settings.angles = left->angles;
        settings.thrower = thrower;
        settings.low = low;
        settings.high = high;
        settings.player = player;
        settings.model = gCatcherModelKey;
        settings.idle = gCatchIdleKey;
        settings.rightCatch = gCatchRightKey;
        settings.leftCatch = gCatchLeftKey;
        settings.eatBoth = gCatchEatBothKey;
        settings.eatRight = gCatchEatRightKey;
        settings.eatLeft = gCatchEatLeftKey;
        settings.headClip = gCatchHeadKey;
        if (spawn_catcher(&settings)) {
            if (gSongHandle) {
                music_stop_handle(gSongHandle, 0);
                gSongHandle = 0;
            }
            gCatchSongData = load_rom_block(gSongTable[song].start,
                                        gSongTable[song].end - gSongTable[song].start);
            if (gCatchSongData) {
                result = 1;
            }
        }
    }
    return result;
}
