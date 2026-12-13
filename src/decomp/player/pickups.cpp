#include "player.hpp"

namespace recovered {
using namespace player;
namespace {
constexpr Word intensity = 0xA0;
constexpr Word snackId = 0xA4, pulseStep = 0xA8;
constexpr Word range = 0xA4, clueId = 0xA8, clueName = 0xAC;
constexpr Address touchSnack = 0x8004B7F0, pulseSnack = 0x8004B87C;
constexpr Address checkItem = 0x8004BA30;
constexpr Address readName = revision(0x8007FA30,0x8007FA90);
constexpr Address randomBelow = revision(0x80068CD4,0x80068D24);

void spawnPickup(const Frame& frame, Address definition, bool snack) {
    const auto mem = frame.mem;
    auto& cpu = frame.cpu;
    const Address model = frame.call(entry::findModel,{mem.u32(world::archive),definition});
    const Word kind = snack ? 5 : 6;
    (snack ? cpu.r17 : cpu.r18) = extend(model);
    cpu.r5 = kind;
    if(!model) return;

    const Word prefix = snack ? 8 : 24;
    const Word bytes = prefix + 4*mem.u32(model);
    const Address actorPtr = frame.call(entry::newActor,{world::actorList,kind,
        snack ? pulseSnack : checkItem,snack ? touchSnack : 0,0,0,bytes});
    cpu.r16 = cpu.r5 = extend(actorPtr);
    if(!actorPtr) return;

    if(!frame.call(entry::attachModel,{mem.u32(world::archive),actorPtr,model,
                                      actorPtr+actor::state+prefix,0})) {
        frame.call(entry::releaseActor,{actorPtr});
        cpu.r2 = 0;
        return;
    }

    if(!snack) {
        frame.call(readName,{actorPtr+clueName,definition});
        mem.put32(actorPtr+range,mem.u32(definition+0x34));
    }
    copyVector(mem,actorPtr+actor::position,definition+0x74);
    copyVector(mem,actorPtr+actor::angles,definition+0x5C);
    cpu.r3 = extend(copyVector(mem,actorPtr+actor::scale,definition+0x68));
    mem.put32(actorPtr+(snack ? snackId : clueId),mem.u32(definition+0x38));
    if(snack) {
        const Word phase = frame.call(randomBelow,{8});
        mem.put32(actorPtr+intensity,0xBFF+phase*128);
        mem.put32(actorPtr+pulseStep,128);
    }
    frame.call(entry::enableActor,{actorPtr});
    cpu.r2 = extend(actorPtr);
}
} // namespace

void collect_snack(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x38,0x30,{Frame::s0,Frame::ra});
    const Address snack = Word(ctx->r4);
    const Address other = Word(ctx->r5);
    ctx->r16 = extend(snack);
    const Word type = frame.mem.u32(other+4);
    ctx->r3 = extend(type);
    ctx->r2 = 0;
    if(type!=4 && type!=17) return;
    if(!frame.call(revision(0x8005E218,0x8005E268),{other,snack,frame.sp+0x10,frame.sp+0x20}))
        return;

    if(frame.call(0x80049494,{1})) {
        frame.call(entry::playSound,{snack,0x88,0,4096});
        frame.call(0x8003F3F0,{frame.mem.u32(snack+snackId)});
        frame.call(entry::releaseActor,{snack});
    }
    // Contact is acknowledged even when the courage meter is already full.
    ctx->r2 = 1;
}

void pulse_snack(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram,__func__};
    const Address snack = Word(ctx->r4);
    ctx->r2 = extend(mem.u32(snack+actor::suspended));
    if(ctx->r2) return;

    if(mem.s32(snack+intensity)<0xC00) {
        mem.put32(snack+pulseStep,128);
        mem.put32(snack+intensity,0xBFF);
    }
    if(mem.s32(snack+intensity)>=0xFFF) {
        mem.put32(snack+pulseStep,-128u);
        mem.put32(snack+intensity,0xFFF);
    }
    const Word current = mem.u32(snack+intensity);
    const Word step = mem.u32(snack+pulseStep);
    mem.put32(snack+intensity,current+step);
    ctx->r2 = extend(current+step);
    ctx->r3 = extend(step);
}

void spawn_snack(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x20,{Frame::s2,Frame::ra,Frame::s1,Frame::s0});
    const Address def = Word(ctx->r4);
    ctx->r18 = extend(def);
    if(frame.call(0x8003F3C4,{frame.mem.u32(def+0x38)}))
        spawnPickup(frame,def,true);
    else ctx->r2 = 0;
}

void pickup_name(uint8_t*, recomp_context* ctx) {
    ctx->r2 = extend(Word(ctx->r4)+clueName);
}
void pickup_id(uint8_t* ram, recomp_context* ctx) {
    ctx->r2 = extend(Memory{ram,__func__}.u32(Word(ctx->r4)+clueId));
}

void check_pickup(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x80,0x70,{Frame::s2,Frame::ra,Frame::s1,Frame::s0});
    const auto mem = frame.mem;
    const Address item = Word(ctx->r4);
    const Address delta = frame.sp+0x10;
    const Address vector = frame.sp+0x20;
    const Address matrix = frame.sp+0x30;
    ctx->r18 = extend(item);
    ctx->r2 = extend(mem.u32(item+actor::suspended));
    if(ctx->r2) return;

    const Address body = mem.u32(world::playerBody);
    for(Word i=0; i<12; i+=4) {
        const Word playerCoord = mem.u32(body+actor::position+i);
        const Word itemCoord = mem.u32(item+actor::position+i);
        mem.put32(delta+i,playerCoord-itemCoord);
    }
    frame.call(revision(0x80056CF4,0x80056D44),{delta});
    ctx->r3 = extend(mem.u32(item+range));
    const bool close = ctx->r2 < ctx->r3;
    ctx->r2 = 0;
    if(!close || !(mem.u16(world::pad)&0x8000)) return;
    ctx->r2 = mem.u16(world::previousButtons)&0x8000;
    if(ctx->r2) return;

    // The A edge only applies to objects ahead of the player. Resolve the
    // horizontal vector in the player's frame to test the local Z sign.
    const Address facing = mem.u32(world::playerBody);
    mem.put32(vector,0);
    const Word heading = mem.u32(facing+actor::heading);
    mem.put32(vector+8,0);
    mem.put32(vector+4,heading);
    frame.call(entry::rotate,{vector,matrix});
    const Address playerPtr = mem.u32(world::playerBody);
    const Word x = mem.u32(item+actor::position)-mem.u32(playerPtr+actor::position);
    mem.put32(vector+4,0);
    mem.put32(vector,x);
    const Word z = mem.u32(item+actor::position+8);
    const Word origin = mem.u32(playerPtr+actor::position+8);
    ctx->r3 = extend(origin);
    mem.put32(vector+8,z-origin);
    frame.call(revision(0x80056CB0,0x80056D00),{matrix,vector,vector});
    ctx->r2 = extend(mem.u32(vector+8));
    if(int32_t(ctx->r2)<0) frame.call(0x800496B0,{mem.u32(world::playerBody),item});
}

void spawn_pickup(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x30,0x20,{Frame::s1,Frame::ra,Frame::s2,Frame::s0});
    const Address def = Word(ctx->r4);
    ctx->r17 = extend(def);
    if(frame.call(0x80047E3C)) ctx->r2 = 0;
    else spawnPickup(frame,def,false);
}
} // namespace recovered
