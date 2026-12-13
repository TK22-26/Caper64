#include "script.hpp"

namespace recovered {
using namespace player;
using scene::engine;
namespace {
void rotateSearch(const Frame& frame,Address work,Word angle) {
    auto mem=frame.mem;
    mem.put32(work,0); mem.put32(work+4,angle); mem.put32(work+8,0);
    frame.call(entry::rotate,{work,frame.sp+0x18});
}
void copyPoint(Memory mem,Address to,Address from,recomp_context& cpu) {
    const Word x=mem.u32(from), y=mem.u32(from+4), z=mem.u32(from+8);
    mem.put32(to,x); mem.put32(to+4,y); mem.put32(to+8,z);
    cpu.r2=extend(x);
    cpu.r3=extend(y);
}
constexpr Address clipToFloor=engine(0x8006647C);
constexpr Address distanceTo=engine(0x80056D5C);
}

// If the direct leg clips against the floor mesh, probe eight rotated
// alternatives. Keep the nearest waypoint with an unobstructed second leg.
void find_actor_detour(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0xD0,0xA8,{Frame::fp,Frame::s0,Frame::s1,Frame::s2,Frame::ra,
                                            Frame::s7,Frame::s6,Frame::s5,Frame::s4,Frame::s3});
    auto mem=frame.mem;
    const Address floor=Word(ctx->r4), start=Word(ctx->r5), goal=Word(ctx->r6);
    const Address matrix=frame.sp+0x18, best=frame.sp+0x58, offset=frame.sp+0x68;
    const Address end=frame.sp+0x78, waypoint=frame.sp+0x88, surface=frame.sp+0x98;
    rotateSearch(frame,waypoint,512);
    copyVector(mem,best,goal);
    const Word dx=mem.u32(goal)-mem.u32(start);
    ctx->r3=extend(dx);
    mem.put32(offset+4,0);
    mem.put32(offset,dx);
    const Word dz=mem.u32(goal+8)-mem.u32(start+8);
    mem.put32(offset+8,dz);
    mem.put32(waypoint+4,0);
    mem.put32(waypoint,mem.u32(start)+dx);
    mem.put32(waypoint+8,mem.u32(start+8)+dz);
    // The clear-path branch at 80042B50 skips the initialization of s7.
    // Preserve that caller-provided result, including the corresponding
    // writeback when it is nonzero.
    Word found=Word(ctx->r23);
    if(frame.call(clipToFloor,{mem.u32(world::floorMesh),floor,surface,start,waypoint})) {
        found=0;
        int nearest=999999;
        const Word x=mem.u32(offset), z=mem.u32(offset+8);
        mem.put32(frame.sp+0xA4,end);
        mem.put32(offset,x*4);
        mem.put32(offset+8,z*4);
        for(unsigned attempt=0;attempt<8;++attempt) {
            frame.call(entry::transform,{matrix,offset,offset});
            const Word px=mem.u32(start)+mem.u32(offset);
            mem.put32(waypoint+4,0);
            mem.put32(waypoint,px);
            mem.put32(waypoint+8,mem.u32(start+8)+mem.u32(offset+8));
            frame.call(clipToFloor,{mem.u32(world::floorMesh),floor,surface,start,waypoint});
            copyPoint(mem,end,goal,*ctx);
            const Address endpoint=mem.u32(frame.sp+0xA4);
            if(frame.call(clipToFloor,{mem.u32(world::floorMesh),mem.u32(surface),surface,waypoint,endpoint}))
                continue;
            const int distance=int32_t(frame.call(distanceTo,{goal,waypoint}));
            ctx->r3=extend(Word(distance));
            if(!found || distance<nearest) {
                nearest=distance;
                copyPoint(mem,best,waypoint,*ctx);
                found=1;
            }
        }
    }
    if(found) copyPoint(mem,goal,best,*ctx);
    ctx->r2=extend(found);
}

// Sample an arc away from the target and choose the longest traversable ray.
void find_actor_escape(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0xB0,0x90,{Frame::s5,Frame::s2,Frame::s1,Frame::s6,Frame::s0,
                                            Frame::ra,Frame::s4,Frame::s3});
    auto mem=frame.mem;
    const Address floor=Word(ctx->r4), start=Word(ctx->r5), target=Word(ctx->r6), result=Word(ctx->r7);
    const Address matrix=frame.sp+0x18, best=frame.sp+0x58, ray=frame.sp+0x68;
    const Address candidate=frame.sp+0x78, surface=frame.sp+0x88;
    rotateSearch(frame,candidate,Word(-1024));
    const Word dx=mem.u32(start)-mem.u32(target);
    mem.put32(candidate+4,0);
    mem.put32(candidate,dx*10);
    mem.put32(candidate+8,(mem.u32(start+8)-mem.u32(target+8))*10);
    frame.call(entry::transform,{matrix,candidate,ray});
    rotateSearch(frame,candidate,256);
    const auto project=[&](Address dest) {
        const Word x=mem.u32(start)+mem.u32(ray);
        mem.put32(dest+4,0);
        mem.put32(dest,x);
        mem.put32(dest+8,mem.u32(start+8)+mem.u32(ray+8));
    };
    project(best);
    int longest=0;
    for(unsigned i=0;i<8;++i) {
        project(candidate);
        frame.call(clipToFloor,{mem.u32(world::floorMesh),floor,surface,start,candidate});
        const int distance=int32_t(frame.call(distanceTo,{start,candidate}));
        if(distance>longest) {
            copyVector(mem,best,candidate);
            longest=distance;
        }
        frame.call(entry::transform,{matrix,ray,ray});
    }
    copyPoint(mem,result,best,*ctx);
}

void plan_actor_turn(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x20,{Frame::s0,Frame::s1,Frame::ra,Frame::s2});
    auto mem=frame.mem;
    const Address actor=Word(ctx->r4), state=Word(ctx->r5), target=frame.sp+0x10;
    copyPoint(mem,target,state+0x48,*ctx);
    frame.call(0x80042CBC,{mem.u32(state+0x24),actor+0x0C,target,target});
    const Word bearing=-frame.call(entry::angle,{0,0,-mem.u32(target+8),mem.u32(target)})&0xFFF;
    const Word heading=-frame.call(entry::angle,{-mem.u32(actor+0x14),mem.u32(actor+0x0C),
                                                  -mem.u32(target+8),mem.u32(target)})&0xFFF;
    const Word current=mem.u32(actor+0x28)&0xFFF;
    const Word frames=mem.u32(state+0x80), timer=mem.u32(state+0x88);
    mem.put32(state+0xB4,current<<12);
    mem.put32(state+0xB8,frames);
    mem.put32(state+0xBC,timer);
    int turn=int((heading-current)&0xFFF);
    if(turn>=2048) turn-=4096;
    if(turn>256 || turn< -256) {
        if(((heading-bearing)&0xFFF)<2048) {
            if(turn<0) turn+=4096;
        } else if(turn>0) turn-=4096;
    }
    if(turn>2048 || turn< -2048) {
        const Word length=mem.u32(state+0xB8), hold=mem.u32(state+0xBC);
        mem.put32(state+0xB8,2*length);
        mem.put32(state+0xBC,2*hold);
    }
    const Word duration=mem.u32(state+0xB8);
    if(!duration) { do_break(0x80042FD4); return; }
    const Word velocity=Word(turn*4096/int32_t(duration));
    mem.put32(state+0xB0,velocity);
    ctx->r2=extend(velocity);
    ctx->r3=extend(duration);
}
} // namespace recovered
