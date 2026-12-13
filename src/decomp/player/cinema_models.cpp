#include "cinema.hpp"
#include "script.hpp"

namespace recovered {
using namespace player;
using scene::data;
using scene::engine;
namespace {
// A carried item and a speaking actor use the same object layout. Only the
// latter gets a tracking callback, a base model, and an attached script.
void buildCastMember(const Frame& frame,Address director,Address record,bool animated) {
    auto mem=frame.mem;
    auto& cpu=frame.cpu;
    const Address model=frame.call(entry::findModel,{mem.u32(world::archive),record});
    if(!model) return;
    const Word bytes=0xE8+4*mem.u32(model);
    const Address body=frame.call(entry::newActor,{world::actorList,15,animated ? 0x800473E8u : 0u,
                                                   0,animated ? 0x800474A4u : 0u,0,bytes});
    if(!body) return;
    const auto destroy=[&] {
        frame.call(entry::releaseActor,{body});
        cpu.r2=0;
    };
    if(animated) {
        const Address base=frame.call(entry::findModel,{mem.u32(world::archive),data(0x800934C8)});
        if(!frame.call(entry::attachModel,{mem.u32(world::archive),body,base,body+0x188,0})) {
            destroy(); return;
        }
    }
    if(!frame.call(entry::attachModel,{mem.u32(world::archive),body,model,body+0x18C,
                                       animated ? mem.u32(body+0x188) : 0u})) {
        destroy(); return;
    }
    frame.call(script::copyString,{body+actor::state,record});
    if(animated) {
        const bool fading=mem.u32(script::fadeTicks)!=0;
        mem.put32(body+0x150,record+16);
        mem.put32(body+0x128,director);
        mem.put32(body+0x140,0);
        mem.put32(body+0x184,0);
        mem.put32(body+0xE8,0);
        mem.put32(body+0x130,4096);
        mem.put32(body+0xFC,0);
        mem.put32(body+0x12C,0);
        mem.put32(body+0xB8,0);
        if(!fading) mem.put32(data(0x800C1568),1);
        mem.put32(body+0x148,fading ? 8 : 1);
        mem.put32(body+0x40,1);
        cpu.r3=4096;
    } else mem.put32(body+0x184,0);
    frame.call(entry::enableActor,{body});
    cpu.r2=extend(body);
}
}

void create_cutscene_item(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x20,{Frame::s2,Frame::ra,Frame::s1,Frame::s0});
    buildCastMember(frame,0,Word(ctx->r4),false);
}
void create_cutscene_actor(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x38,0x20,{Frame::s4,Frame::s2,Frame::ra,Frame::s3,Frame::s1,Frame::s0});
    buildCastMember(frame,Word(ctx->r4),Word(ctx->r5),true);
}

void test_prop_contact(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x58,0x48,{Frame::s1,Frame::s0,Frame::ra});
    const Address prop=Word(ctx->r4), moving=Word(ctx->r5);
    const Address point=frame.sp+0x18, normal=frame.sp+0x28, zero=frame.sp+0x38;
    if(!frame.call(engine(0x8005E218),{moving,prop,point,normal})) return;
    for(unsigned offset:{8u,4u,0u}) frame.mem.put32(zero+offset,0);
    ctx->r2=frame.call(engine(0x8005EA68),{point,moving+actor::velocity,normal,zero,0xFFFF})!=0;
}

void handle_prop_contact(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    frame.call(0x80047650);
}

void animate_room_prop(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x18,{Frame::s0,Frame::ra});
    auto mem=frame.mem;
    const Address prop=Word(ctx->r4);
    const Word suspended=mem.u32(prop+actor::suspended);
    if(suspended) { ctx->r2=extend(suspended); return; }
    if(!mem.u32(prop+0xA8)) { ctx->r2=0; return; }
    frame.call(entry::applyPose,{prop,prop+0xAC,mem.u32(prop+0xA8),mem.u32(prop+0xA4),0});
    const Word next=mem.u32(prop+0xA4)+1;
    const Address clip=mem.u32(prop+0xA8);
    mem.put32(prop+actor::transformValid,0);
    mem.put32(prop+0xA4,next);
    const Word length=mem.u32(clip);
    ctx->r3=extend(length);
    ctx->r2=next<length;
    if(!ctx->r2) mem.put32(prop+0xA4,0);
}

void create_room_prop(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x38,0x20,{Frame::s1,Frame::ra,Frame::s3,Frame::s2,Frame::s0});
    auto mem=frame.mem;
    const Address spec=Word(ctx->r4);
    const Address model=frame.call(entry::findModel,{mem.u32(world::archive),spec});
    if(!model) return;
    const Address clip=frame.call(entry::findClip,{mem.u32(world::archive),spec+16});
    const Word solid=mem.u32(spec+0x30);
    ctx->r3=extend(solid);
    const Address prop=frame.call(entry::newActor,{scene::layers[2],solid ? 2u : 1u,clip ? 0x800476E8u : 0u,
                                                   solid ? 0x800476CCu : 0u,0,0,8+4*mem.u32(model)});
    if(!prop) return;
    const Address joints=prop+0xAC;
    if(!frame.call(entry::attachModel,{mem.u32(world::archive),prop,model,joints,0})) {
        frame.call(entry::releaseActor,{prop});
        ctx->r2=0;
        return;
    }
    copyVector(mem,prop+actor::position,spec+0x74);
    copyVector(mem,prop+actor::angles,spec+0x5C);
    const Word x=mem.u32(spec+0x68), y=mem.u32(spec+0x6C), z=mem.u32(spec+0x70);
    mem.put32(prop+actor::scale,x); mem.put32(prop+actor::scale+4,y); mem.put32(prop+actor::scale+8,z);
    ctx->r3=extend(y);
    clearVector(mem,prop+actor::velocity);
    const Word start=mem.u32(spec+0x34);
    mem.put32(prop+0xA8,clip);
    mem.put32(prop+0xA4,start);
    if(clip) frame.call(engine(0x8005F590),{joints,clip,mem.u32(prop+0xA4)});
    frame.call(entry::enableActor,{prop});
    ctx->r2=extend(prop);
}
} // namespace recovered
