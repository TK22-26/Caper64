#include "script.hpp"

namespace recovered {
using namespace player;
using scene::engine;

void pulse_script_actor(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const Address state=Word(ctx->r5);
    if(mem.s32(state+0x94)<0xC00) {
        mem.put32(state+0x90,128);
        mem.put32(state+0x94,0xBFF);
    }
    if(mem.s32(state+0x94)>=0xFFF) {
        mem.put32(state+0x94,0xFFF);
        mem.put32(state+0x90,Word(-128));
    }
    const Word value=mem.u32(state+0x94), step=mem.u32(state+0x90);
    mem.put32(state+0x94,value+step);
    mem.put32(Word(ctx->r4)+0xA0,value+step);
    ctx->r2=extend(value+step);
    ctx->r3=extend(step);
}

void play_actor_sound(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    const Address body=Word(ctx->r4);
    Word sound=Word(ctx->r5), gain=4096;
    if(sound&0x8000) {
        sound=(sound&0x7FFF)+frame.mem.u32(body+0x150);
        gain=frame.mem.u32(body+0x118);
    }
    ctx->r3=extend(sound);
    frame.call(entry::playSound,{body,sound&0xFFFF,0,gain});
}

void update_actor_shadow(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s0,Frame::ra,Frame::s1});
    auto mem=frame.mem;
    const Address body=Word(ctx->r4), state=Word(ctx->r5);
    const auto shadow=[&]{return mem.u32(state+0x124);};
    Word height;
    if(mem.u32(shadow()+0x4C)) {
        if(!mem.u32(body+actor::transformValid)) frame.call(engine(0x8005B6D8),{body});
        height=whole(mem.u32(mem.u32(shadow()+0x4C)+0xC8));
    } else height=mem.u32(body+0x10);
    mem.put32(shadow()+0x64,mem.u32(state+0xCC)-height);
    const Address shape=shadow();
    const Word reduction=-2u*mem.u32(shape+0x64);
    const Word size=4096-(int32_t(reduction)>0xE00 ? 0xE00 : reduction);
    // This version rounds signed products toward zero. The cutscene
    // counterpart uses a logical right shift instead.
    mem.put32(shape+0x78,whole(mem.u32(state+0xD0)*size));
    const Word width=whole(mem.u32(state+0xD4)*size);
    mem.put32(shadow()+0x80,width);
    const Address translated=shadow();
    const Word raised=mem.u32(translated+0x64)+6;
    mem.put32(translated+0x64,raised);
    mem.put32(body+actor::transformValid,0);
    ctx->r2=extend(raised);
    ctx->r3=extend(translated);
}

void update_script_actor(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s0,Frame::ra,Frame::s1});
    auto mem=frame.mem;
    const Address body=Word(ctx->r4), state=body+actor::state;
    ctx->r2=extend(mem.u32(body+actor::suspended));
    if(ctx->r2) return;
    frame.call(0x80043750,{body,state});
    if(mem.u32(body+0x1C8)) frame.call(0x8004353C,{body,state});
    ctx->r3=extend(mem.u32(body+0xA0));
    ctx->r2=4096;
    if(ctx->r3!=4096) frame.call(0x80043010,{body,state});
    if(const Address voice=mem.u32(body+0xC4)) frame.call(0x80039C48,{body,voice});
}

void release_actor_audio(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::s0,Frame::ra});
    const Address body=Word(ctx->r4);
    if(const Address voice=frame.mem.u32(body+0xC4)) frame.call(0x80039B3C,{voice});
    if(const Address song=frame.mem.u32(body+0xA4)) {
        frame.call(0x80039FBC,{song,frame.mem.u32(body+0x13C),0});
        frame.mem.put32(body+0xA4,0);
    }
}

void create_script_actor(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x38,0x20,{Frame::s2,Frame::ra,Frame::s3,Frame::s1,Frame::s0});
    auto mem=frame.mem;
    const Address spawn=Word(ctx->r4);
    const Address model=frame.call(entry::findModel,{mem.u32(world::archive),spawn});
    if(!model) return;
    const Address body=frame.call(entry::newActor,{world::actorList,12,0x80044084,0x800434D8,
                                                   0x80044100,0x80043060,0x128+4*mem.u32(model)});
    if(!body) return;
    const auto destroy=[&] { frame.call(entry::releaseActor,{body}); ctx->r2=0; };
    const Address base=frame.call(entry::findModel,{mem.u32(world::archive),scene::data(0x800933C4)});
    if(!frame.call(entry::attachModel,{mem.u32(world::archive),body,base,body+0x1C4,0})) {
        destroy(); return;
    }
    const Address archive=mem.u32(world::archive), root=mem.u32(body+0x1C4);
    if(!frame.call(entry::attachModel,{archive,body,model,body+0x1CC,root})) {
        destroy(); return;
    }
    frame.call(script::copyString,{body+0xCC,spawn});
    frame.call(script::copyString,{body+0xDC,spawn+0x20});
    copyVector(mem,body+actor::position,spawn+0x74);
    copyVector(mem,body+actor::angles,spawn+0x5C);
    const Word x=mem.u32(spawn+0x68), y=mem.u32(spawn+0x6C), z=mem.u32(spawn+0x70);
    mem.put32(body+actor::scale,x); mem.put32(body+actor::scale+4,y); mem.put32(body+actor::scale+8,z);
    ctx->r3=extend(y);

    // Initialize the script context, including local flags and eight
    // signed halfword variables, before the spawn callback can see it.
    for(Word field:{0x18Cu,0x1C0u,0x190u,0x1C8u,0xC4u,0x104u,0x17Cu,0x150u,0x11Cu,0x108u})
        mem.put32(body+field,0);
    mem.put32(body+0x118,4096);
    mem.put32(body+0x130,0);
    mem.put32(body+0xA4,0);
    mem.put32(body+0x110,1);
    mem.put32(body+0xC8,0);
    for(Word i=0;i<4;++i) mem.put8(body+0xAB-i,0);
    for(Word group:{0xBAu,0xC2u}) for(Word i=0;i<4;++i) mem.put16(body+group-2*i,0);
    frame.call(entry::enableActor,{body});
    const Address script=frame.call(0x80042608,{mem.u32(scene::data(0x800C1548)),body+0xDC});
    mem.put32(body+0xAC,script);
    if(script && frame.call(0x800424EC,{mem.u32(body+0xAC),body,body+actor::state,0,0,0,0})==1) {
        destroy(); return;
    }
    ctx->r2=extend(body);
}
} // namespace recovered
