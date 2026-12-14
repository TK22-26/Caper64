#ifndef CAPER_SCHEDULER_H
#define CAPER_SCHEDULER_H

#include "common.h"
#include "sdk/scheduler.h"

typedef struct SceneClient {
    struct SceneClient *next;
    MessageQueue *events;
} SceneClient;

typedef struct {
    s16 type;
    s16 port;
    u32 command;
    void *buffer;
    u32 size;
} ControllerRequest;

typedef struct {
    u32 resetCountdown;
    s32 resetState;
    u32 retraces;
    s16 retraceMessage;
    s16 resetMessage;
    MessageQueue audio;
    void *audioBuffer[8];
    MessageQueue graphics;
    void *graphicsBuffer[8];
    MessageQueue video;
    void *videoBuffer[8];
    MessageQueue sp;
    void *spBuffer[8];
    MessageQueue dp;
    void *dpBuffer[8];
    MessageQueue ready;
    void *readyBuffer[8];
    Thread videoThread;
    Thread audioThread;
    Thread graphicsThread;
    SceneClient *clients;
    ScheduledTask *runningGraphics;
    ScheduledTask *runningAudio;
    ScheduledTask *waitingGraphics;
    s32 reset;
} SceneScheduler;

enum { SCENE_RUNNING, SCENE_RESET_WAIT, SCENE_RESET_STOP };
enum { SCENE_RETRACE = 1, SCENE_RESET = 3 };

extern SceneScheduler gSceneScheduler;
extern MessageQueue gFrameQueue;
extern MessageQueue gAudioRetraceQueue;
extern MessageQueue gAudioTaskReplyQueue;
extern MessageQueue gControllerSerialQueue;
extern volatile s32 gControllerSerialState;
extern ControllerRequest gControllerRequest;
extern MessageQueue gControllerWorkerQueue;

s32 initialize_video_scheduler(void);
MessageQueue *scheduler_audio_queue(SceneScheduler *scheduler);
MessageQueue *scheduler_graphics_queue(SceneScheduler *scheduler);
void scheduler_initialize(SceneScheduler *scheduler, VideoMode *mode, u8 retraces);
void scheduler_notify_clients(SceneScheduler *scheduler, void *message);
void scheduler_add_client(SceneScheduler *scheduler, SceneClient *client, MessageQueue *queue);
void scheduler_remove_client(SceneScheduler *scheduler, SceneClient *client);
void scheduler_wait_framebuffer(SceneScheduler *scheduler, ScheduledTask *task);
void scheduler_video_worker(void *argument);
void scheduler_audio_worker(void *argument);
void scheduler_graphics_worker(void *argument);

void controller_worker(void *argument);

void scheduler_request_reset(SceneScheduler *scheduler);

extern s32 gRetraceCounter;

#endif
