#include "cinema.hpp"
#include "script.hpp"

namespace recovered {
using namespace player;
using scene::data;
using scene::engine;

void restore_cutscene_camera(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const Address old=mem.u32(Word(ctx->r4)+0xA8);
    mem.put32(world::activeCamera,old);
    ctx->r2=extend(old);
}

void tint_cutscene_color(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    const Word intensity=Word(ctx->r4);
    for(unsigned i=0;i<3;++i) {
        const Word channel=(mem.u8(Word(ctx->r5)+i)*intensity)>>12;
        ctx->r2=channel<256;
        ctx->r3=ctx->r2 ? channel : 255;
        mem.put8(Word(ctx->r6)+i,uint8_t(ctx->r3));
    }
}

void create_cutscene_director(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x40,0x20,{Frame::s4,Frame::s5,Frame::ra,Frame::s3,
                                            Frame::s2,Frame::s1,Frame::s0});
    auto mem=frame.mem;
    const Address scene=Word(ctx->r4);
    const Address director=frame.call(entry::newActor,{player::scene::layers[0],14,0x800446FC,0,
                                                        0,0,0x54+4*mem.u32(scene)});
    if(!director) return;
    frame.call(engine(0x8005B3E8),{0,12});
    frame.call(engine(0x8005B3E8),{0,4});
    const bool fading=mem.u32(script::fadeTicks)!=0;
    for(Word field:{0xF4u,0xF0u,0xECu}) mem.put32(director+field,0);
    if(fading) mem.put32(director+0xF4,1);
    else {
        mem.put32(mem.u32(data(0x800B3228))+0x40,1);
        mem.put32(mem.u32(world::playerBody)+0x40,1);
        for(Address body=mem.u32(data(0x800BBA40));body;body=mem.u32(body+0x68)) {
            if(mem.u32(body+0x108)) {
                mem.put32(body+0x40,1);
                mem.put32(body+0x108,0);
            }
        }
    }
    const Address state=director+actor::state;
    mem.put32(state,scene);
    mem.put32(state+4,mem.u32(world::activeCamera));
    const Address camera=mem.u32(world::activeCamera);
    for(unsigned i=0;i<0x40;i+=16) {
        const Word x=mem.u32(camera+i), y=mem.u32(camera+i+4);
        const Word z=mem.u32(camera+i+8), w=mem.u32(camera+i+12);
        ctx->r3=extend(y);
        mem.put32(state+8+i,x); mem.put32(state+12+i,y);
        mem.put32(state+16+i,z); mem.put32(state+20+i,w);
    }
    mem.put32(world::activeCamera,state+8);
    // Each track starts with an offset from the scene record. A failed
    // creation leaves the director and any earlier tracks for scene cleanup.
    ctx->r6=extend(camera+0x40);
    ctx->r7=extend(state+0x48);
    for(Word i=0;i<mem.u32(scene);++i) {
        const Address record=scene+mem.u32(scene+4+4*i);
        const Address track=frame.call(0x800474CC,{director,record});
        mem.put32(state+0x54+4*i,track);
        if(!track) return;
    }
    mem.put32(data(0x800BAF90),1);
    ctx->r2=extend(director);
}

void start_named_cutscene(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::s0,Frame::ra});
    const Address record=frame.call(0x80042608,{frame.mem.u32(data(0x800BBA7C)),Word(ctx->r4)});
    ctx->r2=record && frame.call(0x80044B64,{record});
}

void find_cutscene_actors(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s0,Frame::s2,Frame::s1,Frame::ra});
    auto mem=frame.mem;
    const Address name=Word(ctx->r4);
    Address matches=0;
    for(Address actor=mem.u32(data(0x800BBA4C));actor;actor=mem.u32(actor+0x68)) {
        if(frame.call(script::compareString,{actor+0xA4,name})==0) {
            mem.put32(actor+0x84,matches);
            matches=actor;
        }
    }
    ctx->r2=extend(matches);
}

void play_cutscene_sound(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::s0,Frame::ra});
    const Address body=Word(ctx->r4);
    Word sound=Word(ctx->r5), gain=4096;
    if(sound&0x8000) {
        sound=(sound&0x7FFF)+frame.mem.u32(body+0xE8);
        gain=frame.mem.u32(body+0x130);
    }
    ctx->r3=extend(sound);
    frame.mem.put32(body+0x12C,frame.call(entry::playSound,{body,sound&0xFFFF,0,gain}));
}

void update_cutscene_shadow(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s0,Frame::ra,Frame::s1});
    auto mem=frame.mem;
    const Address body=Word(ctx->r4), state=Word(ctx->r5);
    const auto shadow=[&]{return mem.u32(state+cinema::local::shadow);};
    Word height;
    if(mem.u32(shadow()+0x4C)) {
        if(!mem.u32(body+actor::transformValid)) frame.call(engine(0x8005B6D8),{body});
        height=whole(mem.u32(mem.u32(shadow()+0x4C)+0xC8));
    } else height=mem.u32(body+0x10);
    mem.put32(shadow()+0x64,mem.u32(state+0x98)-height);
    const Address shape=shadow();
    const Word reduction=-2u*mem.u32(shape+0x64);
    const Word size=4096-(int32_t(reduction)>0xE00 ? 0xE00 : reduction);
    mem.put32(shape+0x78,(mem.u32(state+0x90)*size)>>12);
    const Word width=(mem.u32(state+0x94)*size)>>12;
    mem.put32(shadow()+0x80,width);
    const Address translated=shadow();
    const Word raised=mem.u32(translated+0x64)+6;
    mem.put32(translated+0x64,raised);
    mem.put32(body+actor::transformValid,0);
    ctx->r2=extend(raised);
    ctx->r3=extend(translated);
}

void update_cutscene_actor(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x10,{Frame::s1,Frame::ra,Frame::s5,Frame::s4,Frame::s3,Frame::s2,Frame::s0});
    auto mem=frame.mem;
    const Address body=Word(ctx->r4), state=body+actor::state;
    const Word suspended=mem.u32(body+actor::suspended);
    if(suspended) { ctx->r2=extend(suspended); return; }
    for(;;) {
        const auto phase=cinema::Phase(mem.u32(state+cinema::local::phase));
        if(phase==cinema::Phase::ready || (phase==cinema::Phase::skip && mem.u32(state+0xA0)!=5))
            frame.call(0x80044FF0,{body,state});
        else if(!frame.call(0x80046C40,{body,state})) break;
    }
    const Address shape=mem.u32(state+cinema::local::shadow);
    if(shape) frame.call(0x80044F10,{body,state});
    else ctx->r2=0;
}

void release_cutscene_item(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    const Address item=frame.mem.u32(Word(ctx->r4)+0xB8);
    if(item) frame.call(entry::releaseActor,{item});
}
} // namespace recovered
