#include "room_pak.h"

extern const char gPakReturnToOptions[];

s32 require_pak_save(void)
{
    s32 status;

    do {
        status = OPEN_GAME_NOTE(1, 1);
        switch (status) {
        case 0:
            if (gGameNoteHeader.occupied & 7) {
                break;
            }
            status = -3;
            /* Fall through - an empty note also has no save. */
        case -2:
        case -3:
        case -7:
            if (show_pak_dialog(11, 1) == gPakReturnToOptions) {
                status = PAK_CANCEL;
            }
            break;
        default:
            status = resolve_pak_status(status, 1, 1);
            if (status != PAK_CANCEL) {
                status = -3;
            }
            break;
        }
    } while (status && status != PAK_CANCEL);
    return status;
}
