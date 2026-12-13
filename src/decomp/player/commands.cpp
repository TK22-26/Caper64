#include "player.hpp"

namespace recovered {
using namespace player;
namespace {
constexpr Address courage = world::courage;
constexpr Address damageBlocked = revision(0x800B2F88,0x800B2FE8);
constexpr Address actionActive = revision(0x800BB110,0x800BB170);
constexpr Address setListener = 0x80039F78;
constexpr Address holdActor = revision(0x8005B3E8,0x8005B438);

Word field(Memory mem, const recomp_context& cpu, Word offset) {
    return mem.u32(Word(cpu.r4)+actor::state+offset);
}
} // namespace

void player_floor(uint8_t* ram, recomp_context* ctx) {
    ctx->r2 = extend(field({ram,__func__},*ctx,state::floor));
}
void player_camera_yaw(uint8_t* ram, recomp_context* ctx) {
    ctx->r2 = extend(field({ram,__func__},*ctx,state::cameraYaw));
}
void player_pace(uint8_t* ram, recomp_context* ctx) {
    ctx->r2 = extend(field({ram,__func__},*ctx,state::pace));
}
void player_action(uint8_t* ram, recomp_context* ctx) {
    ctx->r2 = extend(field({ram,__func__},*ctx,state::action));
}
void player_can_take_hit(uint8_t* ram, recomp_context* ctx) {
    ctx->r2 = field({ram,__func__},*ctx,state::cooldown)==0;
}

void reposition_player(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x58,0x48,{Frame::s0,Frame::s1,Frame::ra});
    const auto mem = frame.mem;
    const Address body = Word(ctx->r4);
    const Address position = body+actor::position;
    const Address goal = Word(ctx->r5);
    const Address cell = body+actor::state+state::floor;
    const Address result = frame.sp+0x40;
    ctx->r16 = extend(body);
    ctx->r17 = extend(goal);

    const Address hit = frame.call(entry::findFloor,{mem.u32(world::floorMesh)});
    mem.put32(result,hit);
    if(hit) {
        ctx->r3 = extend(copyVector(mem,position,goal));
        ctx->r2 = extend(mem.u32(result));
        mem.put32(cell,Word(ctx->r2));
    } else {
        // A requested position outside the mesh is clipped horizontally. The
        // Y coordinate is retained and no guest scratch Y component is cleared.
        const Address delta = frame.sp+0x20;
        const Address original = frame.sp+0x30;
        for(unsigned i : {0u,8u}) {
            const Word step = (mem.u32(goal+i)-mem.u32(position+i))<<12;
            mem.put32(original+i,step);
            mem.put32(delta+i,step);
        }
        frame.call(revision(0x8006580C,0x8006585C),{mem.u32(world::floorMesh),mem.u32(cell),
                                                   result,position,delta,original,70,0});
        mem.put32(cell,mem.u32(result));
        for(unsigned i : {0u,8u}) {
            const Word step = whole(mem.u32(delta+i));
            const Word value = mem.u32(position+i)+step;
            mem.put32(position+i,value);
            ctx->r2 = extend(value);
            ctx->r3 = extend(step);
        }
    }
    mem.put32(body+actor::transformValid,0);
}

void sync_player_heading(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::s0,Frame::ra});
    const Address body = Word(ctx->r4), data = body+actor::state;
    ctx->r16 = extend(body);
    const Address cell = frame.mem.u32(data+state::floor);
    const Address shot = frame.mem.u32(cell+floor::camera);
    ctx->r2 = 0;
    if(!shot) return;

    const Word yaw = Player::viewYaw(frame,shot);
    frame.mem.put32(data+state::cameraYaw,yaw);
    frame.mem.put32(data+state::steeringYaw,yaw);
    ctx->r2 = extend(yaw);
}

void player_pose_sound(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s0,Frame::s1,Frame::ra});
    const auto mem = frame.mem;
    const Address body = Word(ctx->r4);
    const Address cell = body+actor::state+state::floor;
    ctx->r16 = extend(body);
    Word sound = Word(ctx->r5);
    if(sound&0x8000) {
        const Word variant = mem.u32(mem.u32(cell)+floor::id);
        sound = (sound&0x7FFF)+variant;
        ctx->r3 = extend(variant);
    }
    ctx->r17 = extend(sound);
    if(Address camera = mem.u32(mem.u32(cell)+floor::camera))
        frame.call(setListener,{camera+0x10});
    frame.call(entry::playSound,{body,sound&0xFFFF,0,4096});
    frame.call(setListener,{body+actor::position});
}

void adjust_player_courage(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram,__func__};
    const int change = int32_t(ctx->r4);
    bool applied = false;
    if(change) {
        const int before = mem.s32(courage);
        if(change>0) {
            ctx->r3 = extend(Word(before));
            applied = before<7;
        } else {
            applied = before>0;
        }
        if(applied) mem.put32(courage,Word(before)+Word(change));
    }
    // Even a zero delta repairs a pre-existing out-of-range value. Only a
    // permitted change counts towards the routine's boolean return.
    if(mem.s32(courage)>7) mem.put32(courage,7);
    if(mem.s32(courage)<0) mem.put32(courage,0);
    ctx->r2 = applied;
}

void hit_player(uint8_t* ram, recomp_context* ctx) {
    const auto blocked = Memory{ram,__func__}.u32(damageBlocked);
    Frame frame(ram,ctx,__func__,0x20,0x10,{Frame::s0,Frame::s1,Frame::ra});
    const auto mem = frame.mem;
    const Address body = Word(ctx->r4), data = body+actor::state;
    const Word change = Word(ctx->r5), cooldown = Word(ctx->r6);
    ctx->r16 = extend(body);
    ctx->r17 = extend(cooldown);
    ctx->r2 = extend(blocked ? blocked : mem.u32(data+state::cooldown));
    if(ctx->r2) return;

    frame.call(0x80049494,{change});
    const Word yaw = mem.u32(data+state::cameraYaw);
    const Address clip = mem.u32(data+state::hurt);
    const bool weak = mem.s32(courage)<4;
    mem.put32(data+state::idleTimer,idlePeriod);
    mem.put32(data+state::action,Word(Action::hold));
    mem.put32(data+state::pace,0);
    mem.put32(data+state::cooldown,cooldown);
    clearVector(mem,body+actor::velocity);
    mem.put32(data+state::animate,1);
    mem.put32(data+state::finishOnWrap,1);
    mem.put32(data+state::steeringYaw,yaw);
    mem.put32(data+state::clip,clip);
    ctx->r3 = weak;
    ctx->r2 = 1;
    if(weak) {
        const Address alternate = mem.u32(data+state::hurtWeak);
        mem.put32(data+state::clip,alternate);
        ctx->r2 = extend(alternate);
    }
    mem.put32(data+state::frame,0);
}

void refresh_player_lighting(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x18,0x10,{Frame::ra});
    const Address cell = field(frame.mem,*ctx,state::floor);
    ctx->r2 = extend(cell);
    if(Address shot = frame.mem.u32(cell+floor::camera))
        frame.call(0x80049844,{Word(ctx->r4),shot});
}

namespace {
void beginAction(const Frame& frame, Player player, Word argument, bool pickup) {
    auto& cpu = frame.cpu;
    const auto mem = frame.mem;
    const auto [body,data] = player;
    cpu.r2 = extend(mem.u32(data+state::action));
    if(cpu.r2) return;

    mem.put32(data+state::pace,0);
    mem.put32(data+state::animate,0);
    mem.put32(data+state::clip,0);
    mem.put32(data+state::finishOnWrap,0);
    player.restPose(frame);
    mem.put32(body+actor::transformValid,0);
    mem.put32(data+state::action,Word(pickup ? Action::narrowView : Action::soundCue));
    if(pickup) mem.put32(data+state::item,argument);
    frame.call(holdActor,{body,12});

    const Word yaw = mem.u32(data+state::cameraYaw);
    const Address clip = pickup ? 0 : mem.u32(data+state::pickupHigh);
    if(pickup) {
        mem.put32(data+state::timer,12);
        mem.put32(data+state::zoomStep,5*4096);
        mem.put32(data+state::screenHeight,240*4096);
    }
    mem.put32(actionActive,1);
    mem.put32(data+state::idleTimer,idlePeriod);
    if(!pickup) mem.put32(data+state::timer,argument);
    clearVector(mem,body+actor::velocity);
    if(!pickup) {
        mem.put32(data+state::animate,1);
        mem.put32(data+state::finishOnWrap,1);
        mem.put32(data+state::frame,0);
    }
    mem.put32(data+state::steeringYaw,yaw);
    if(!pickup) mem.put32(data+state::clip,clip);
    cpu.r2 = idlePeriod;
    cpu.r3 = pickup ? extend(yaw) : 1;
}
} // namespace

void player_start_cue(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::s0,Frame::ra,Frame::s1});
    const Address body = Word(ctx->r4);
    ctx->r16 = extend(body);
    ctx->r17 = extend(Word(ctx->r5));
    beginAction(frame,{body,body+actor::state},Word(ctx->r5),false);
}
void player_start_pickup(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x18,{Frame::s1,Frame::ra,Frame::s2,Frame::s0});
    const Address body = Word(ctx->r4);
    ctx->r17 = extend(body);
    ctx->r18 = extend(Word(ctx->r5));
    beginAction(frame,{body,body+actor::state},Word(ctx->r5),true);
}

void lock_player(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x20,0x18,{Frame::s0,Frame::ra});
    const auto mem = frame.mem;
    const Address body = Word(ctx->r4), data = body+actor::state;
    ctx->r16 = extend(body);
    mem.put32(data+state::idleTimer,idlePeriod);
    mem.put32(data+state::lock,1);
    clearVector(mem,body+actor::velocity);
    mem.put32(data+state::action,Word(Action::holdAlternate));
    mem.put32(data+state::animate,0);
    mem.put32(data+state::clip,0);
    mem.put32(data+state::pace,0);
    mem.put32(data+state::finishOnWrap,0);
    Player{body,data}.restPose(frame);
    mem.put32(body+actor::transformValid,0);
}

void unlock_player(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram,__func__};
    const Address data = Word(ctx->r4)+actor::state;
    mem.put32(data+state::lock,0);
    mem.put32(data+state::action,0);
}
} // namespace recovered
