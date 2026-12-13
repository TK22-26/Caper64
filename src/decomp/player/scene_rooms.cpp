#include "scene.hpp"

namespace recovered {
using namespace player;
namespace {
using namespace player::scene;

void playRoom(const Frame& frame) {
    const auto mem = frame.mem;
    if(mem.u32(demo)) {
        if(!frame.call(0x80044D38,{mem.u32(data(0x800BFAC0))})) {
            for(Address slot:{demo,retryRoom,data(0x800BB054)}) mem.put32(slot,0);
            for(Address slot:{events,exitEpisode,data(0x800BB088),finishRoom}) mem.put32(slot,1);
        }
    }
    frame.call(0x8003D01C);
    frame.call(0x8003DE94);
    if(!mem.u32(exitEpisode) && mem.u32(retryRoom)) {
        frame.call(0x8003F2D4);
        mem.put32(retryRoom,0);
    }
}
} // namespace

void reset_room_events(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const Address base = Word(ctx->r4);
    for(Word field:{0u,8u,12u,0x20u,0x60u,0x24u}) mem.put32(base+field,0);
}

void reset_episode_events(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s1,Frame::s0,Frame::ra});
    for(Word i=0; i<roomCount; ++i) frame.call(0x8003DE30,{roomStates+i*stateSize});
    ctx->r2=0;
}

void leave_room(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    const auto mem = frame.mem;
    const auto active = [&] {
        const Word index=mem.u32(room);
        ctx->r3=extend(index);
        return roomStates+stateSize*index+0x20;
    };
    const Address object = mem.u32(active());
    ctx->r4 = extend(object);
    if(object) {
        frame.call(0x80039B3C);
        mem.put32(active(),0);
    }
    frame.call(0x8003D798);
    frame.call(0x8003DD98);
    frame.call(engine(0x800607CC),{mem.u32(world::archive)});
}

void find_room_index(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x10,{Frame::s2,Frame::s1,Frame::s0,Frame::s3,Frame::ra});
    const Address name = Word(ctx->r4);
    for(Word i=0;; ++i) {
        const Word chapter = frame.mem.u32(episode);
        const Episode directory(chapter);
        if(i>=frame.mem.u32(directory.rooms())) {
            ctx->r3 = extend(20*chapter);
            ctx->r2 = extend(-1u);
            return;
        }
        const Address names = frame.mem.u32(directory.names());
        ctx->r3 = extend(names);
        if(!frame.call(revision(0x8007F920,0x8007F980),{name,frame.mem.u32(names+4*i)})) {
            ctx->r2=extend(i);
            return;
        }
    }
}

void run_episode_rooms(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x10,{Frame::s2,Frame::s0,Frame::ra,Frame::s3,Frame::s1});
    const auto mem = frame.mem;
    Word result=1;
    while(!mem.u32(exitEpisode)) {
        const Word index=frame.call(0x8003DF24,{roomName});
        if(index==Word(-1)) { result=0; break; }
        mem.put32(screenMode,0);
        mem.put32(finishRoom,0);
        mem.put32(retryRoom,0);
        result=frame.call(0x8003DDE8,{index});
        if(!result) break;
        playRoom(frame);
    }
    ctx->r2=extend(result);
}
} // namespace recovered
