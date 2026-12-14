#ifndef CAPER_ROOM_APPROACH_H
#define CAPER_ROOM_APPROACH_H

#include "room_script.h"

/* Opcodes 0x90 and 0x91 use the same operands and choose different targets. */
typedef struct {
    s8 opcode, speed, turnStep, targetStep;
    s32 packedRange;
    char animation[16];
} ApproachCommand;

void start_actor_approach(ApproachCommand *command, RoomActor *actor,
                          RoomScriptState *state, RoomActor *target);

#endif
