#include "sequence/track.h"

void tick_level_curve(MusicTrack *track)
{
    u8 value;

    do {
        track->levelClock += 256;
        if (--track->levelStep == 0) {
            value = *track->levelPC++;
            if (value >= 128) {
                track->level = value & 0x7F;
                value = *track->levelPC++;
                if (value >= 128) {
                    track->levelStep = (value & 0x7F) << 8;
                    track->levelStep += *track->levelPC++ + 2;
                } else {
                    track->levelStep = value + 2;
                }
            } else {
                track->level = value;
                track->levelStep = 1;
            }
        }
    } while (track->levelClock - track->clock < 0);
}
