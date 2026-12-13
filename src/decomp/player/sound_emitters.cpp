#include "audio.hpp"

namespace recovered {
using namespace player;
namespace {
using namespace player::audio;
constexpr Address allocateSource=0x80054CAC, buildCone=0x80039508;
constexpr Word bytes=0x5C, previousDistance=0x34, track=0x48, musicSource=0x50;

struct Emitter {
    const Frame& frame;
    Memory mem;
    const Address base;
    explicit Emitter(const Frame& caller)
        : frame(caller),mem(frame.mem),base(frame.call(allocateSource,{bytes})) {}

    Address voiceSlot() const { return base+source::voice; }
    void setup(bool cone,bool music,bool fixed) const {
        mem.put32(base+source::parameter,0);
        mem.put32(base+source::pitch,0);
        mem.put32(base+previousDistance,0);
        mem.put32(base+source::useRegion,cone);
        mem.put32(base+musicSource,music);
        mem.put32(base+source::frozen,fixed);
    }
    void mix(Address location) const {
        frame.call(spatialize,{listener,location,base+source::level,base+source::pan,base+source::distance});
    }
    void region(Address body,Address center,Word heading,Word aperture) const {
        frame.cpu.r3=extend(copyVector(mem,base+source::position,center));
        mem.put32(base+source::body,body);
        frame.call(buildCone,{base,center,heading,aperture});
        mix(center);
        if(!frame.call(testRegion,{base,body+actor::position})) mem.put32(base+source::level,0);
    }
    Address link(bool fixed=false) const {
        const Address previous=mem.u32(emitterList);
        mem.put32(emitterList,base);
        mem.put32(base+source::next,previous);
        frame.cpu.r3=fixed ? 1 : extend(previous);
        return base;
    }
    Address discard() const {
        frame.call(scene::release,{base});
        return 0;
    }
    bool play(Word sound,bool fixed=false) const {
        const Word level=fixed ? 128 : mem.u32(base+source::level);
        const Word pan=fixed ? 128 : mem.u32(base+source::pan);
        const Word voice=frame.call(startVoice,{sound,level,pan,0,Word(-1)});
        mem.put32(voiceSlot(),voice);
        return voice!=0;
    }
};

Address attachedTrack(const Frame& frame,Address actor,Word start,Word end,Address region,
                      bool directional) {
    const Emitter sourceNode(frame);
    const Address node=sourceNode.base;
    if(!node) return 0;
    const auto mem=frame.mem;
    const Address buffer=frame.call(scene::readBlock,{start,end-start});
    mem.put32(node+track,buffer);
    if(!buffer) return sourceNode.discard();
    if(directional) {
        sourceNode.setup(true,true,false);
        const Word heading=mem.u32(frame.sp+0x40), aperture=mem.u32(frame.sp+0x44);
        sourceNode.region(actor,region,heading,aperture);
    } else sourceNode.mix(actor+player::actor::position);
    const Word voice=frame.call(engine(0x80069B90),{mem.u32(node+track)});
    mem.put32(sourceNode.voiceSlot(),voice);
    if(!voice) {
        frame.call(scene::release,{mem.u32(node+track)});
        return sourceNode.discard();
    }
    const Word handle=directional ? voice : mem.u32(sourceNode.voiceSlot());
    const Word level=mem.u32(node+source::level);
    if(!directional) {
        sourceNode.setup(false,true,false);
        mem.put32(node+source::body,actor);
    }
    frame.call(setVolume,{handle,level});
    frame.call(setPan,{mem.u32(sourceNode.voiceSlot()),mem.u32(node+source::pan)});
    return sourceNode.link();
}
} // namespace

void create_fixed_sound(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::s1,Frame::ra,Frame::s0});
    const Word sound=Word(ctx->r4);
    const Emitter node(frame);
    if(!node.base) { ctx->r2=0; return; }
    if(!node.play(sound,true)) { ctx->r2=node.discard(); return; }
    const auto mem=frame.mem;
    mem.put32(node.base+source::level,128);
    mem.put32(node.base+source::pan,128);
    mem.put32(node.base+source::sound,sound);
    node.setup(false,false,true);
    mem.put32(node.base+source::body,0);
    ctx->r2=extend(node.link(true));
}

void create_actor_sound(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::s2,Frame::s1,Frame::ra,Frame::s0});
    const Address body=Word(ctx->r4);
    const Word sound=Word(ctx->r5);
    const Emitter node(frame);
    if(!node.base) { ctx->r2=0; return; }
    node.mix(body+actor::position);
    if(!node.play(sound)) { ctx->r2=node.discard(); return; }
    frame.mem.put32(node.base+source::sound,sound);
    node.setup(false,false,false);
    frame.mem.put32(node.base+source::body,body);
    ctx->r2=extend(node.link());
}

void create_directional_sound(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x18,{Frame::s3,Frame::s4,Frame::s1,Frame::s2,Frame::ra,Frame::s0});
    const Address body=Word(ctx->r4), center=Word(ctx->r6);
    const Word sound=Word(ctx->r5), yaw=Word(ctx->r7);
    const Emitter node(frame);
    if(!node.base) { ctx->r2=0; return; }
    frame.mem.put32(node.base+source::sound,sound);
    node.setup(true,false,false);
    node.region(body,center,yaw,frame.mem.u32(frame.sp+0x40));
    if(!node.play(sound)) { ctx->r2=node.discard(); return; }
    ctx->r2=extend(node.link());
}

void create_actor_track(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x18,{Frame::s3,Frame::s1,Frame::s2,Frame::ra,Frame::s0});
    ctx->r2=extend(attachedTrack(frame,Word(ctx->r4),Word(ctx->r5),Word(ctx->r6),0,false));
}

void create_directional_track(uint8_t* ram,recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x18,{Frame::s4,Frame::s1,Frame::s3,Frame::s2,Frame::ra,Frame::s0});
    ctx->r2=extend(attachedTrack(frame,Word(ctx->r4),Word(ctx->r5),Word(ctx->r6),Word(ctx->r7),true));
}
} // namespace recovered
