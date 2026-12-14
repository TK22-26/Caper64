#include "room_catch.h"

typedef struct {
    u32 start, end;
} CatchSong;

extern void *D_800B7960;
extern CatchSong D_80086630[];
extern const char D_80093680[];
extern const char D_8009368C[];
extern const char D_80093698[];
extern const char D_800936A4[];
extern const char D_800936B0[];
extern const char D_800936BC[];
extern const char D_800936C8[];
extern const char D_800936D4[];

RoomShot *find_mesh_record_108(void *room, const char *name);
CatchMark *find_mesh_record_52(void *room, const char *name);
void music_stop_handle(s32 handle, s32 fade);
void *load_rom_block(u32 eatLeft, u32 length);

s32 start_catch_round(RoomActor *player, const char *camera, const char *leftName,
                      const char *rightName, const char *lowName, const char *highName,
                      const char *throwerName, s32 song)
{
    CatchSettings settings;
    CatchMark *left, *right, *thrower, *low, *high;
    s32 result = 0;

    settings.camera = find_mesh_record_108(D_800B7960, camera);
    if (settings.camera &&
        (left = find_mesh_record_52(D_800B7960, leftName)) &&
        (right = find_mesh_record_52(D_800B7960, rightName)) &&
        (thrower = find_mesh_record_52(D_800B7960, throwerName)) &&
        (low = find_mesh_record_52(D_800B7960, lowName)) &&
        (high = find_mesh_record_52(D_800B7960, highName))) {
        settings.left = left->position;
        settings.right = right->position;
        settings.angles = left->angles;
        settings.thrower = thrower;
        settings.low = low;
        settings.high = high;
        settings.player = player;
        settings.model = D_80093680;
        settings.idle = D_8009368C;
        settings.rightCatch = D_80093698;
        settings.leftCatch = D_800936A4;
        settings.eatBoth = D_800936B0;
        settings.eatRight = D_800936BC;
        settings.eatLeft = D_800936C8;
        settings.headClip = D_800936D4;
        if (spawn_catcher(&settings)) {
            if (D_800B3280) {
                music_stop_handle(D_800B3280, 0);
                D_800B3280 = 0;
            }
            D_800C15AC = load_rom_block(D_80086630[song].start,
                                        D_80086630[song].end - D_80086630[song].start);
            if (D_800C15AC) {
                result = 1;
            }
        }
    }
    return result;
}
