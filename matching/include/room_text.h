#ifndef CAPER_ROOM_TEXT_H
#define CAPER_ROOM_TEXT_H

#include "common.h"

typedef struct {
    const char *key;
    u32 offset;
} RoomTextEntry;

typedef struct {
    u16 first, count;
} RoomTextBucket;

typedef struct {
    RoomTextEntry *entries;
    u32 count;
    RoomTextBucket buckets[256];
} RoomTextIndex;

typedef struct {
    u32 reserved00;
    RoomTextIndex *index;
} RoomTextDirectory;

void relocate_text_directory(RoomTextDirectory *directory);
void *resolve_text_key(RoomTextDirectory *directory, const char *name);

extern RoomTextDirectory *gEpisodeScripts, *gEpisodeText, *gEpisodePaths;
extern RoomTextDirectory *gItemTextDirectory, *gInspectionTextDirectory, *gSharedTextDirectory;

#endif
