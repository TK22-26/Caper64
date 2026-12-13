#include "audio.hpp"

namespace recovered {
using namespace player;
namespace {
using namespace player::audio;
constexpr Address queue = data(0x800946E0), writeIndex = data(0x80094780);
constexpr Address music = data(0x800BFB20), musicHandle = data(0x800B3220);
constexpr Address startTrack = engine(0x80069B90);
constexpr Word slots = 8;

enum class Request : Word { vacant, stop, release, start };
struct Ticket {
    Address buffer, action, output, handle, frames;
    explicit Ticket(Word i) : buffer(queue+20*i), action(buffer+4), output(buffer+8),
                              handle(buffer+12), frames(buffer+16) {}
    void clear(Memory mem,bool clearOutput) const {
        mem.put32(buffer,0);
        if(clearOutput) mem.put32(output,0);
        mem.put32(handle,0);
        mem.put32(action,0);
    }
    bool queued(Memory mem) const {
        return mem.u32(buffer) && mem.u32(output) && Request(mem.u32(action))==Request::start;
    }
    bool poll(const Frame& frame) const {
        const auto mem=frame.mem;
        const Request kind=Request(mem.u32(action));
        if(kind!=Request::stop && kind!=Request::release) return false;
        if(kind==Request::release && !mem.u32(buffer)) return false;
        // Once playback ceases, wait 30 polls before freeing data still
        // reachable from an in-flight audio task.
        const Word delay=mem.u32(frames);
        if(delay==Word(-1)) {
            if(!frame.call(voicePlaying,{mem.u32(handle)})) mem.put32(frames,30);
            return true;
        }
        mem.put32(frames,delay-1);
        if(mem.u32(frames)) return true;
        if(kind==Request::release) frame.call(scene::release,{mem.u32(buffer)});
        clear(mem,false);
        return false;
    }
};

void pushStop(const Frame& frame,Request kind,Word buffer,Word handle) {
    const auto mem=frame.mem;
    const Word index=mem.u32(writeIndex);
    const Ticket entry(index);
    mem.put32(entry.frames,Word(-1));
    mem.put32(writeIndex,index+1);
    mem.put32(entry.buffer,buffer);
    mem.put32(entry.handle,handle);
    mem.put32(entry.action,Word(kind));
    const bool fits=int32_t(index+1)<int32_t(slots);
    if(!fits) mem.put32(writeIndex,0);
    frame.cpu.r3=fits;
    frame.cpu.r2=extend(20*index);
}

void stopTrack(const Frame& frame) {
    if(const Address current=frame.mem.u32(music)) {
        frame.call(0x80039FBC,{current,frame.mem.u32(musicHandle),0});
        frame.mem.put32(music,0);
        frame.mem.put32(musicHandle,0);
    }
}
} // namespace

void retire_music_buffer(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s0,Frame::s1,Frame::ra});
    const Address buffer=Word(ctx->r4);
    const Word handle=Word(ctx->r5), fade=Word(ctx->r6);
    const auto mem=frame.mem;
    for(Word i=0; i<slots; ++i) {
        const Ticket entry(i);
        if(mem.u32(entry.buffer)==buffer && Request(mem.u32(entry.action))==Request::start)
            entry.clear(mem,true);
    }
    frame.call(stopVoice,{handle,fade,3,queue+slots*20});
    pushStop(frame,Request::release,buffer,handle);
}

void defer_voice_stop(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::s0,Frame::ra});
    const Word handle=Word(ctx->r4);
    frame.call(stopVoice);
    pushStop(frame,Request::stop,0,handle);
}

void defer_music_start(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    for(Word i=0; i<slots; ++i) {
        const Ticket queued(i);
        if(queued.queued(mem)) queued.clear(mem,true);
    }
    const Word index=mem.u32(writeIndex);
    const Ticket entry(index);
    mem.put32(entry.buffer,Word(ctx->r4));
    mem.put32(writeIndex,index+1);
    mem.put32(entry.output,Word(ctx->r5));
    mem.put32(entry.action,Word(Request::start));
    const bool fits=int32_t(index+1)<int32_t(slots);
    if(!fits) mem.put32(writeIndex,0);
    ctx->r2=fits;
    ctx->r3=extend(index*20);
}

void poll_audio_transitions(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x38,0x10,{Frame::s6,Frame::s5,Frame::fp,Frame::s7,Frame::s3,
                                          Frame::s2,Frame::s1,Frame::s0,Frame::s4,Frame::ra});
    const auto mem=frame.mem;
    bool busy=false;
    for(Word i=0; i<slots; ++i) if(Ticket(i).poll(frame)) busy=true;
    ctx->r3=!busy;
    if(!busy) {
        for(Word i=0; i<slots; ++i) {
            const Ticket entry(i);
            const Address buffer=mem.u32(entry.buffer);
            if(!buffer || !mem.u32(entry.output) || Request(mem.u32(entry.action))!=Request::start)
                continue;
            const Word handle=frame.call(startTrack,{buffer});
            const Address slot=mem.u32(entry.output);
            ctx->r3=extend(slot);
            mem.put32(slot,handle);
            entry.clear(mem,true);
        }
    }
    ctx->r2=busy;
}

void load_music_track(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::s0,Frame::ra});
    const Address range=data(0x800865D0)+8*Word(ctx->r4);
    const auto mem=frame.mem;
    stopTrack(frame);
    const Word start=mem.u32(range), end=mem.u32(range+4);
    const Address track=frame.call(scene::readBlock,{start,end-start});
    mem.put32(music,track);
    if(track) mem.put32(musicHandle,frame.call(startTrack,{track}));
}

void stop_music_track(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    stopTrack(frame);
}
} // namespace recovered
