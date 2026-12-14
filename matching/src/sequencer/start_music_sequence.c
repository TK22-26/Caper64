#include "common.h"
#include "sequence/track.h"

static __inline__ void relocate_streams(u32 *source, u32 address, s32 count)
{
    u32 *words;
    u32 base;
    s32 i;

    words = source;
    base = address;
    for (i = 0; i < count; i++) {
        if (words[i]) {
            words[i] += base;
        }
    }
}

s32 start_music_sequence(void *data)
{
    SongInfo *song = data;
    s32 count = song->streamCount;
    s32 handle;
    s32 i;
    MusicTrack *track;

    if (!song->relocated) {
        song->relocated = 1;
        relocate_streams((u32 *)&song->streams, (u32)data, 7);
        relocate_streams((u32 *)song->streams, (u32)data, count);
        relocate_streams((u32 *)song->levels, (u32)data, count);
        relocate_streams((u32 *)song->pitches, (u32)data, count);
    }
    handle = gNextAudioHandle++;
    track = &gMusicTracks[choose_track_slot(song, -1)];
    reset_track_state(track);
    track->override = 1;
    track->song = song;
    track->status |= 3;
    track->pc = track->start = song->control;
    track->handle = handle;

    for (i = 0; i < count; i++) {
        if (song->streams[i]) {
            track = &gMusicTracks[choose_track_slot(song, i)];
            reset_track_state(track);
            track->override = 1;
            track->song = song;
            track->status |= 1;
            track->levelPC = track->levelStart = song->levels[i];
            track->pitchPC = track->pitchStart = song->pitches[i];
            track->pc = track->start = song->streams[i];
            track->handle = handle;
        }
    }
    gPrimarySoundBank = NULL;
    return handle;
}
