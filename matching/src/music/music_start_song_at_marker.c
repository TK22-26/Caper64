#include "common.h"
#include "sequence/track.h"
#include "sequence/commands.h"

s32 music_start_song_at_marker(SongInfo *song, s32 marker)
{
    s32 handle = start_music_sequence(song);
    MusicTrack *track;
    s32 i;

    for (i = 0, track = gMusicTracks; i < gTrackCapacity; i++, track++) {
        if (track->handle == handle && track->song == song && track->pc) {
            u8 command;

        nextCommand:
            command = *track->pc;
            if (command >= 0x80) {
                if (command == 0xAB && track->pc[1] == marker) {
                    goto foundMarker;
                }
                track->pc = gTrackCommandHandlers[command & 0x7F](track, track->pc + 1);
            } else {
                track->pc++;
                if (track->override) {
                    track->velocity = *track->pc++;
                    if (track->velocity >= 0x80) {
                        track->velocity &= 0x7F;
                        track->override = 0;
                        track->overrideValue = track->velocity;
                    }
                } else {
                    track->velocity = track->overrideValue;
                }
                if (track->noteLength == 0 || track->notePending) {
                    u8 duration;

                    track->notePending = 0;
                    duration = *track->pc++;
                    if (duration < 0x80) {
                        track->duration = duration;
                    } else {
                        track->duration = ((duration & 0x7F) << 8) + *track->pc++;
                    }
                } else {
                    track->duration = track->noteLength;
                }
                track->clock += track->duration << 8;
            }
            if (track->pc) {
                goto nextCommand;
            }
        foundMarker:
            track->noteEnd = track->clock;
            if (track->pc) {
                u8 *pc = track->pc + 2;
                s32 duration = *pc++;

                if (duration >= 128) {
                    duration &= 0x7F;
                    duration <<= 8;
                    duration |= *pc++;
                }
                track->elapsed = 0;
                track->duration = duration;
                track->pc = pc;
                track->clock -= duration << 8;
            }
            track->panSource = track->clock;
            if (track->levelPC) {
                tick_level_curve(track);
            }
            if (track->pitchPC) {
                tick_pitch_curve(track);
            }
        }
    }
    queue_clear_voice_flag(handle);
    return handle;
}
