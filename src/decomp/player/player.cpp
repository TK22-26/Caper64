#include "player.hpp"

namespace recovered {
using namespace player;

void steer_player(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    const int style = frame.mem.s32(world::controlStyle);
    ctx->r3 = extend(Word(style));
    ctx->r2 = style < 2 ? 1 : 2;
    switch(style) {
    case 0: frame.call(entry::analog); break;
    case 1: frame.call(entry::tank); break;
    case 2: frame.call(entry::digital); break;
    default: break; // The original leaves the previous command untouched.
    }
}

void update_player(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::s0,Frame::ra,Frame::s1});
    const auto mem = frame.mem;
    const Address body = Word(ctx->r4);
    const Address data = body+actor::state;
    ctx->r16 = extend(body);
    ctx->r17 = extend(data);

    const Word suspended = mem.u32(body+actor::suspended);
    if(suspended) {
        ctx->r2 = extend(suspended);
        return;
    }
    const Word cooldown = mem.u32(data+state::cooldown);
    if(cooldown) mem.put32(data+state::cooldown,cooldown-1);
    frame.call(entry::act,{body,data});

    const Player player{body,data};
    if(!mem.u32(data+state::animate) || !mem.u32(data+state::clip)) {
        mem.put32(body+actor::transformValid,0);
        player.restPose(frame);
        return;
    }

    // The pose callback can change the clip or frame. Re-read both after it.
    constexpr Address notify = 0x8004941C;
    frame.call(entry::applyPose,{body,data+state::joints,mem.u32(data+state::clip),
                                 mem.u32(data+state::frame),notify});
    const Word next = mem.u32(data+state::frame)+1;
    const Address clip = mem.u32(data+state::clip);
    mem.put32(body+actor::transformValid,0);
    mem.put32(data+state::frame,next);
    const Word length = mem.u32(clip);
    ctx->r3 = extend(length);
    ctx->r2 = extend(next)<extend(length);
    if(ctx->r2) return;

    const Word finish = mem.u32(data+state::finishOnWrap);
    mem.put32(data+state::frame,0);
    ctx->r2 = extend(finish);
    if(finish) {
        mem.put32(data+state::finishOnWrap,0);
        mem.put32(data+state::animate,0);
        mem.put32(data+state::clip,0);
        frame.call(entry::advanceAction,{body,data});
    }
}

namespace {
// The resident name table contains two models followed by ten animation names,
// each padded to 12 bytes. Their load order matters on partial archive failure.
constexpr Word animations[] = {
    state::rest, state::walk, state::run, state::idleA, state::idleB,
    state::pickupLow, state::pickupHigh, state::hurt, state::hurtWeak, state::reverse
};

bool attachResources(const Frame& frame, Player player, Address model) {
    const auto mem = frame.mem;
    const auto [body,data] = player;
    if(!frame.call(entry::attachModel,{mem.u32(world::archive),body,model,data+state::joints,0}))
        return false;

    const Address shadow = frame.call(entry::findModel,{mem.u32(world::archive),world::modelNames+12});
    frame.cpu.r17 = extend(shadow);
    frame.cpu.r5 = extend(body);
    if(!shadow || !frame.call(entry::attachModel,{mem.u32(world::archive),body,shadow,data+state::shadow,0}))
        return false;

    Address name = world::modelNames+24;
    for(Word slot : animations) {
        const Address clip = frame.call(entry::findClip,{mem.u32(world::archive),name});
        mem.put32(data+slot,clip);
        if(!clip) return false;
        name += 12;
    }
    return true;
}

void placePlayer(const Frame& frame, Player player, Address spawn) {
    const auto [body,data] = player;
    const auto mem = frame.mem;
    mem.put32(mem.u32(data+state::shadow)+0x78,6000);
    mem.put32(mem.u32(data+state::shadow)+0x80,6000);
    const Address shadow = mem.u32(data+state::shadow);
    mem.put32(shadow+0x64,mem.u32(shadow+0x64)+6);

    mem.put32(data+state::idleTimer,idlePeriod);
    for(Word field : {state::cooldown,state::clip,state::frame,state::animate,state::finishOnWrap,
                      state::cameraYaw,state::action,state::waitForNeutral,state::lock,state::trigger,state::pace})
        mem.put32(data+field,0);

    copyVector(mem,body+actor::position,spawn);
    frame.cpu.r3 = extend(copyVector(mem,body+actor::angles,spawn+12));
    const Address cell = frame.call(entry::findFloor,{mem.u32(world::floorMesh),body+actor::position});
    mem.put32(data+state::floor,cell);
    if(!cell) return;

    const Word id=mem.u32(cell+floor::id);
    const Address floorRecord=mem.u32(data+state::floor);
    mem.put32(data+state::floorId,id);
    frame.cpu.r3 = extend(floorRecord);
    if(Address camera = mem.u32(floorRecord+floor::camera)) {
        frame.call(entry::updateCamera,{body,camera});
        camera = mem.u32(mem.u32(data+state::floor)+floor::camera);
        const Word yaw = Player::viewYaw(frame,camera);
        mem.put32(data+state::steeringYaw,yaw);
        mem.put32(data+state::cameraYaw,yaw);
    }
}
} // namespace

void create_player(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x38,0x20,{Frame::s3,Frame::ra,Frame::s2,Frame::s1,Frame::s0});
    const auto mem = frame.mem;
    const Address spawn = Word(ctx->r4);
    ctx->r19 = extend(spawn);

    const Address model = frame.call(entry::findModel,{mem.u32(world::archive),world::modelNames});
    ctx->r17 = extend(model);
    ctx->r5 = 4;
    if(!model) return;
    constexpr Address onMessage = 0x80049298;
    const Word extensionBytes = state::joints + 4*mem.u32(model);
    const Address body = frame.call(entry::newActor,{world::actorList,4,entry::update,
                                                    entry::defaultContact,0,onMessage,extensionBytes});
    ctx->r16 = ctx->r5 = extend(body);
    if(!body) return;

    Player player{body,body+actor::state};
    ctx->r18 = extend(player.data);
    if(!attachResources(frame,player,model)) {
        frame.call(entry::releaseActor,{body});
        ctx->r2 = 0;
        return;
    }

    placePlayer(frame,player,spawn);
    player.restPose(frame);
    mem.put32(world::activeCamera,player.data+state::camera);
    frame.call(entry::enableActor,{body});
    ctx->r2 = extend(body);
}
} // namespace recovered
