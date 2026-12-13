#include "script.hpp"

namespace recovered {
using namespace player;
using scene::engine;

void position_script_actor(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x58,0x48,{Frame::s0,Frame::ra,Frame::s1});
    auto mem=frame.mem;
    const Address body=Word(ctx->r4), target=Word(ctx->r5), surface=frame.sp+0x40;
    const bool grounded=mem.u32(body+0xC8)!=0;
    bool direct=!grounded;
    if(grounded) {
        const Address floor=frame.call(entry::findFloor,{mem.u32(world::floorMesh)});
        mem.put32(surface,floor);
        direct=floor!=0;
    }
    if(direct) {
        const Word x=mem.u32(target), y=mem.u32(target+4), z=mem.u32(target+8);
        mem.put32(body+0x0C,x); mem.put32(body+0x10,y); mem.put32(body+0x14,z);
        ctx->r2=extend(x); ctx->r3=extend(y);
        if(grounded) {
            const Address floor=mem.u32(surface);
            mem.put32(body+0xC8,floor);
            ctx->r2=extend(floor);
        }
    } else {
        // If the requested point lies outside the mesh, clip the horizontal
        // displacement to the reachable part of the current floor.
        const Address delta=frame.sp+0x20, extra=frame.sp+0x30;
        const Word dx=(mem.u32(target)-mem.u32(body+0x0C))<<12;
        mem.put32(extra,dx); mem.put32(delta,dx);
        const Word dz=(mem.u32(target+8)-mem.u32(body+0x14))<<12;
        const Address mesh=mem.u32(world::floorMesh);
        mem.put32(extra+8,dz); mem.put32(delta+8,dz);
        const Word radius=mem.u32(body+0x128);
        frame.call(engine(0x8006580C),{mesh,mem.u32(body+0xC8),surface,body+actor::position,delta,extra,radius,0});
        mem.put32(body+0xC8,mem.u32(surface));
        for(Word offset:{0u,8u}) {
            const Word step=whole(mem.u32(delta+offset));
            const Address field=body+actor::position+offset;
            const Word value=mem.u32(field)+step;
            mem.put32(field,value);
            ctx->r2=extend(value); ctx->r3=extend(step);
        }
    }
    mem.put32(body+actor::transformValid,0);
}

void move_script_actor(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x58,0x48,{Frame::s2,Frame::s1,Frame::ra,Frame::s0});
    auto mem=frame.mem;
    const Address body=Word(ctx->r4), state=Word(ctx->r5);
    const Address position=body+actor::position, delta=frame.sp+0x20, extra=frame.sp+0x30;
    const Address surface=frame.sp+0x40;
    copyVector(mem,delta,body+actor::velocity);
    const Address mesh=mem.u32(world::floorMesh);
    const Word radius=mem.u32(state+0x84);
    frame.call(engine(0x8006580C),{mesh,mem.u32(state+0x24),surface,position,delta,extra,radius,0});
    const Word height=frame.call(engine(0x80064E78),{mem.u32(surface),position});
    mem.put32(body+0x10,height);
    mem.put32(state+0xCC,height);
    copyVector(mem,body+actor::velocity,delta);
    const Address floor=mem.u32(surface);
    const Word floorNumber=mem.u32(floor+0x70);
    mem.put32(state+0x24,floor);
    mem.put32(state+0xAC,floorNumber);
    for(unsigned i=0;i<3;++i) {
        const Word step=whole(mem.u32(delta+4*i));
        const Word value=mem.u32(position+4*i)+step;
        if(i==2) mem.put32(body+actor::transformValid,0);
        mem.put32(position+4*i,value);
        ctx->r2=extend(value); ctx->r3=extend(step);
    }
}

namespace {
struct ActorContact {
    const Frame& frame;
    Memory mem;
    recomp_context& cpu;
    const Address first, second;
    const Address point, normal, deltaA, deltaB;
    ActorContact(const Frame& owner)
        : frame(owner),mem(owner.mem),cpu(owner.cpu),first(Word(cpu.r4)),second(Word(cpu.r5)),
          point(owner.sp+0x20),normal(owner.sp+0x30),deltaA(owner.sp+0x40),deltaB(owner.sp+0x50) {}

    bool intersects() const {
        return frame.call(engine(0x8005E340),{second,first,point,normal,deltaA,deltaB})!=0;
    }
    bool accepts(Address actor,Word reason,Address caller) const {
        const Word id=mem.u32(actor+0x150);
        return frame.call(0x80042520,{mem.u32(actor+0xAC),actor,actor+0xA4,reason,0,id,caller})!=0;
    }
    bool resolve(Address motionA,Address motionB,Word weight) const {
        return frame.call(engine(0x8005ED0C),{point,motionA,normal,motionB,weight})!=0;
    }
    bool againstPlayer() const {
        for(Word offset:{8u,4u,0u}) mem.put32(deltaB+offset,0);
        const Word kind=mem.u32(first+0x130);
        cpu.r3=extend(kind);
        if(kind==3) {
            if(!frame.call(engine(0x8005E218),{second,first,point,normal})) return false;
        } else if(!intersects()) return false;
        if(!mem.u32(first+0xAC) || !accepts(first,1,second)) return false;
        return resolve(second+actor::velocity,deltaB,0xA000);
    }
    bool againstActor() const {
        if(!mem.u32(first+0x130)) return false;
        const Word kind=mem.u32(second+0x130);
        cpu.r3=extend(kind);
        if(!kind || !intersects()) return false;
        if(kind==2 && !accepts(second,2,second)) return false;
        const bool firstMoves=mem.u32(first+0xC8)!=0;
        const bool secondMoves=mem.u32(second+0xC8)!=0;
        if(!firstMoves && !secondMoves) return false;
        return resolve(secondMoves ? second+actor::velocity : deltaA,firstMoves ? first+actor::velocity : deltaB,
                       !firstMoves ? 0xFFFF : secondMoves ? 0x8000 : 0);
    }
};
}

void script_contact_player(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x78,0x60,{Frame::s0,Frame::s1,Frame::ra,Frame::s4,Frame::s3,Frame::s2});
    ctx->r2=ActorContact(frame).againstPlayer();
}
void script_contact_actor(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x80,0x60,{Frame::s1,Frame::ra,Frame::s5,Frame::s4,Frame::s3,Frame::s2,Frame::s0});
    ctx->r2=ActorContact(frame).againstActor();
}
void dispatch_script_contact(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    const Address body=Word(ctx->r4), other=Word(ctx->r5);
    ctx->r3=extend(body);
    const Word kind=frame.mem.u32(other+4);
    if(kind==4) frame.call(0x800431D0,{body,other});
    else if(kind==12 && body!=other) frame.call(0x80043328,{other,body});
    else ctx->r2=0;
}
} // namespace recovered
