#include "scene.hpp"

namespace recovered {
using namespace player;
namespace {
using namespace player::scene;
constexpr Address scriptMachine=0x8003F66C;
constexpr Address actors=data(0x800BBA40);
constexpr Word nextActor=0x68, nextMatch=0x84;

// Build a short-lived reverse list. The actor manager's main list is
// untouched, allowing script commands to remove every matching actor.
template<class Matches>
Address matchingActors(Memory mem,Matches matches) {
    Address first=0;
    for(Address actor=mem.u32(actors); actor; actor=mem.u32(actor+nextActor)) {
        if(matches(actor)) {
            mem.put32(actor+nextMatch,first);
            first=actor;
        }
    }
    return first;
}

void runBlock(const Frame& frame,bool initialize) {
    const auto mem=frame.mem;
    const Address base=Word(frame.cpu.r4);
    const Word direction=mem.u32(frame.sp+0x38), value=mem.u32(frame.sp+0x3C);
    const Address offset=initialize ? 4 : mem.u32(base);
    const Word extra=mem.u32(frame.sp+0x40);
    frame.cpu.r3=extend(value);
    frame.cpu.r4=extend(base+offset);
    mem.put32(frame.sp+0x10,direction);
    mem.put32(frame.sp+0x14,value);
    mem.put32(frame.sp+0x18,extra);
    frame.call(scriptMachine);
}
} // namespace

void find_actors_by_name(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s0,Frame::s2,Frame::s1,Frame::ra});
    const Address name=Word(ctx->r4);
    const auto match=[&](Address actor) {
        return frame.call(revision(0x8007F920,0x8007F980),{actor+0xCC,name})==0;
    };
    ctx->r2=extend(matchingActors(frame.mem,match));
}

void find_actors_by_id(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const Word id=Word(ctx->r4);
    const auto match=[&](Address actor) { return mem.u32(actor+0x11C)==id; };
    ctx->r2=extend(matchingActors(mem,match));
    ctx->r3=0;
}

void start_actor_approach(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x10,{Frame::s1,Frame::s2,Frame::s0,Frame::s3,Frame::ra});
    const auto mem=frame.mem;
    const Address command=Word(ctx->r4), body=Word(ctx->r5), state=Word(ctx->r6), target=Word(ctx->r7);
    ctx->r2=body && state;
    ctx->r3=state!=0;
    if(!body || !state || !target) return;
    const Address surface=frame.call(entry::findFloor,{mem.u32(world::floorMesh),body+actor::position});
    mem.put32(state+0x24,surface);
    if(!surface) return;
    const Address archive=mem.u32(world::archive);
    const Word floorId=mem.u32(surface+0x70);
    mem.put32(state+0xEC,0);
    mem.put32(state+0xAC,floorId);
    const Address clip=frame.call(entry::findClip,{archive,command+8});
    if(mem.u32(state+0x11C)!=clip) mem.put32(state+0xE8,0);
    mem.put32(state+0x11C,clip);
    mem.put32(state+0xE4,1);
    mem.put32(state+0x70,1);
    mem.put32(state+0x84,Word(mem.s8(command+3)));
    mem.put32(state+0x88,Word(mem.s8(command+2)));
    mem.put32(state+0x80,Word(mem.s8(command+1)));
    const Word packed=mem.u32(command+4);
    mem.put32(state+0xC0,packed);
    const Word range=mem.u32(state+0xC0)&0xFFFFF;
    mem.put32(state+0x7C,Word(int32_t(packed)>>20));
    mem.put32(state+0xC4,range);
    mem.put32(state+0xC0,range);
    mem.put32(body+actor::heading,mem.u32(body+actor::heading)&0xFFF);
    const Word x=mem.u32(target+0x0C), y=mem.u32(target+0x10), z=mem.u32(target+0x14);
    mem.put32(state+0x48,x); mem.put32(state+0x4C,y); mem.put32(state+0x50,z);
    ctx->r3=extend(y);
    ctx->r6=extend(z);
    frame.call(0x80042E80,{body,state});
    ctx->r2=4;
    mem.put32(state+0xD8,4);
}

void initialize_script(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x20,{Frame::ra});
    runBlock(frame,true);
}

void update_script(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x20,{Frame::ra});
    runBlock(frame,false);
}

void update_room_script(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x20,{Frame::s0,Frame::s1,Frame::ra});
    const auto mem=frame.mem;
    const Address base=Word(ctx->r4), local=Word(ctx->r6);
    const Word direction=mem.u32(frame.sp+0x40), value=mem.u32(frame.sp+0x44);
    const Word mode=mem.u32(local+0xD8), extra=mem.u32(frame.sp+0x48);
    ctx->r3=extend(mode);
    ctx->r2=0;
    if(!mode) {
        frame.call(scriptMachine,{base+mem.u32(base),Word(ctx->r5),local,Word(ctx->r7),
                                  direction,value,extra});
    } else if(mode==1) {
        const Word current=mem.u32(screenMode);
        ctx->r3=extend(current);
        ctx->r6=extend(extra);
        if(current==3) return;
        frame.call(engine(0x8005B420));
        frame.call(0x800493BC,{mem.u32(world::playerBody)});
        mem.put32(local+0xD8,0);
        ctx->r2=0;
    }
}
} // namespace recovered
