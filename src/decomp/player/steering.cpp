#include "player.hpp"
#include <cmath>

namespace recovered {
using namespace player;
namespace {
enum class Gait { forward, run, backward };
constexpr Word up = 0x800, down = 0x400, left = 0x200, right = 0x100;

// All four control routines reuse the same three guest vectors and matrix.
// The vectors are passed by address to the original fixed-point math helpers.
struct Steering {
    const Frame& frame;
    Memory mem;
    recomp_context& cpu;
    Address body, data;
    Address squares, stick, vector, matrix;

    explicit Steering(const Frame& f)
        : frame(f), mem(f.mem), cpu(f.cpu), body(Word(cpu.r4)), data(Word(cpu.r5)),
          squares(f.sp+0x18), stick(f.sp+0x28), vector(f.sp+0x38), matrix(f.sp+0x48) {}

    void rotation(Address heading) const {
        mem.put32(vector,0);
        const Word yaw = mem.u32(heading);
        mem.put32(vector+8,0);
        mem.put32(vector+4,yaw);
        frame.call(entry::rotate,{vector,matrix});
    }

    void loop(Address current, Word animation) const {
        const Address next = mem.u32(data+animation);
        mem.put32(data+state::animate,1);
        mem.put32(data+state::finishOnWrap,0);
        if(next!=current) {
            mem.put32(data+state::clip,next);
            mem.put32(data+state::frame,0);
        }
        cpu.r3 = extend(animation==state::run ? current : next);
    }

    void move(Gait gait, bool rebuildMatrix) const {
        const bool run = gait==Gait::run;
        const bool reverse = gait==Gait::backward;
        loop(mem.u32(data+state::clip),run ? state::run : reverse ? state::reverse : state::walk);
        if(rebuildMatrix) rotation(body+actor::heading);

        // Forward is negative local Z. The faster stride uses a separate
        // transform routine, even at exactly the same facing angle.
        const int speed = run ? -21 : reverse ? 8 : -8;
        mem.put32(vector,0);
        mem.put32(vector+4,0);
        mem.put32(vector+8,Word(speed*4096));
        frame.call(run ? entry::transformRun : entry::transform,{matrix,vector,body+actor::velocity});
        mem.put32(data+state::pace,run ? 2 : 1);
        mem.put32(data+state::idleTimer,idlePeriod);
        cpu.r2 = idlePeriod;
    }

    void stop(bool allowReverse) const {
        const Address current = mem.u32(data+state::clip);
        cpu.r3 = extend(current);
        const Address run = mem.u32(data+state::run);
        bool moving = current==run;
        if(!moving) {
            const Address walk = mem.u32(data+state::walk);
            moving = current==walk;
            cpu.r2 = extend(walk);
        }
        if(!moving && allowReverse) moving = current==mem.u32(data+state::reverse);
        if(moving) {
            mem.put32(data+state::animate,0);
            mem.put32(data+state::clip,0);
            mem.put32(data+state::finishOnWrap,0);
            Player{body,data}.restPose(frame);
            const Word yaw = mem.u32(data+state::cameraYaw);
            mem.put32(data+state::steeringYaw,yaw);
            mem.put32(body+actor::transformValid,0);
            cpu.r2 = extend(yaw);
        }
        clearVector(mem,body+actor::velocity);
        mem.put32(data+state::pace,0);
    }

    void turn(int step, Address current, Address run) const {
        if(current==run) step/=2;
        const Word yaw = mem.u32(body+actor::heading)-Word(step);
        mem.put32(body+actor::heading,yaw);
        cpu.r2 = extend(yaw);
        cpu.r3 = extend(current);
    }

    void turnDigital() const {
        Address current = mem.u32(data+state::clip);
        Address run = mem.u32(data+state::run);
        if(current!=run) {
            if(current!=mem.u32(data+state::walk) && current!=mem.u32(data+state::reverse)) {
                loop(current,state::walk);
                current = mem.u32(data+state::clip);
            }
            run = mem.u32(data+state::run);
        }
        turn(mem.u16(world::pad)&left ? -50 : 50,current,run);
    }

    void dpad(Word buttons) const {
        if(buttons & (up|down)) {
            rotation(body+actor::heading);
            move(buttons&up ? Gait::run : Gait::backward,false);
        } else if(buttons & (left|right)) {
            // Turn-only input skips the stop path, retaining the previous velocity.
            turnDigital();
            return;
        } else {
            stop(true);
        }

        cpu.r2 = mem.u16(world::pad)&(left|right);
        if(cpu.r2) turnDigital();
    }

    void turnAnalog() const {
        const Address current = mem.u32(data+state::clip);
        if(current!=mem.u32(data+state::run) &&
           current!=mem.u32(data+state::walk) &&
           current!=mem.u32(data+state::reverse))
            loop(current,state::walk);

        const int x = mem.s8(world::pad+2);
        const int step = std::abs(x)>=51 ? 70 : 30;
        const Address active = mem.u32(data+state::clip);
        const Address run = mem.u32(data+state::run);
        turn(x<0 ? -step : step,active,run);
    }

    void tank() const {
        const int y = mem.s8(world::pad+3);
        if(y>=16) {
            rotation(body+actor::heading);
            move(mem.s8(world::pad+3)>=61 ? Gait::run : Gait::forward,false);
        } else if(y<=-16) {
            rotation(body+actor::heading);
            move(Gait::backward,false);
        } else if(std::abs(int(mem.s8(world::pad+2)))>=21) {
            turnAnalog();
            return;
        } else {
            stop(true);
        }
        cpu.r2 = std::abs(int(mem.s8(world::pad+2)))<21;
        if(!cpu.r2) turnAnalog();
    }

    Word stickLength(Address unsignedBias) const {
        rotation(data+state::steeringYaw);
        const Word x = Word(mem.s8(world::pad+2));
        const Word y = Word(mem.s8(world::pad+3));
        mem.put32(stick+4,0);
        mem.put32(stick,x);
        mem.put32(stick+8,-y);
        frame.call(entry::transform,{matrix,stick,stick});
        frame.call(entry::squareAxes,{stick,squares});
        const Word xx = mem.u32(squares);
        const Word yy = mem.u32(squares+4);
        const Word zz = mem.u32(squares+8);
        const Word sum = xx+yy+zz;

        // The original converts an unsigned sum through double, then takes a
        // single-precision root and truncates it before applying any thresholds.
        cpu.f12.d = double(int32_t(sum));
        if(int32_t(sum)<0) {
            cpu.f0.u64 = load_doubleword(mem.ram,extend(unsignedBias),0);
            cpu.f12.d += cpu.f0.d;
        }
        cpu.f12.fl = float(cpu.f12.d);
        cpu.f2.fl = std::sqrt(cpu.f12.fl);
        if(std::isnan(cpu.f2.fl)) {
            frame.call(revision(0x800761F0,0x80076240));
            cpu.f2.fl = cpu.f0.fl;
        }
        cpu.f0.u32l = Word(TRUNC_W_S(cpu.f2.fl));
        return cpu.f0.u32l;
    }

    void relative(bool followSmallCuts) const {
        if(followSmallCuts) {
            const Word last = mem.u32(data+state::steeringYaw);
            const Word current = mem.u32(data+state::cameraYaw);
            // This is a one-sided, wrapped comparison, not angular distance.
            if(((last-current)&0xFFF)<0x400) mem.put32(data+state::steeringYaw,current);
        }
        constexpr Address bias = revision(0x80093518,0x80093578);
        const Word length = stickLength(bias+(followSmallCuts ? 8 : 0));
        const bool locked = mem.u32(data+state::waitForNeutral)!=0;
        if(length<11) {
            mem.put32(data+state::waitForNeutral,0);
        } else if(!locked) {
            const Word angle = frame.call(entry::angle,{0,0,mem.u32(stick+8),mem.u32(stick)});
            mem.put32(body+actor::heading,(angle-0x800)&0xFFF);
            if(length>=26) {
                const Word threshold = followSmallCuts ? 71 : 66;
                move(length>=threshold ? Gait::run : Gait::forward,true);
                return;
            }
        }
        stop(false);
    }
};

void directionalControls(uint8_t* ram, recomp_context* ctx, const char* name, bool stickEnabled) {
    const Word buttons = Memory{ram,name}.u16(world::pad);
    Frame frame(ram,ctx,name,0xA0,0x88,{Frame::s1,Frame::s0,Frame::ra,Frame::s4,Frame::s3,Frame::s2});
    const Steering steering(frame);
    ctx->r16 = extend(steering.data);
    ctx->r17 = extend(steering.body);
    ctx->r18 = extend(steering.matrix);
    ctx->r19 = extend(steering.vector);
    if(stickEnabled && !(buttons & (up|down|left|right))) steering.tank();
    else steering.dpad(buttons);
}

void relativeControls(uint8_t* ram, recomp_context* ctx, const char* name, bool followSmallCuts) {
    Frame frame(ram,ctx,name,0xA0,0x88,
        followSmallCuts ? std::initializer_list<Frame::Saved>{Frame::s2,Frame::s1,Frame::ra,Frame::s4,Frame::s3,Frame::s0}
                        : std::initializer_list<Frame::Saved>{Frame::s2,Frame::s1,Frame::s4,Frame::ra,Frame::s3,Frame::s0});
    const Steering steering(frame);
    ctx->r16 = extend(steering.stick);
    ctx->r17 = extend(steering.data);
    ctx->r18 = extend(steering.body);
    ctx->r19 = extend(steering.matrix);
    ctx->r20 = extend(steering.vector);
    steering.relative(followSmallCuts);
}
} // namespace

void steer_camera_relative(uint8_t* ram, recomp_context* ctx) {
    relativeControls(ram,ctx,__func__,false);
}
void steer_camera_variant(uint8_t* ram, recomp_context* ctx) {
    relativeControls(ram,ctx,__func__,true);
}
void steer_tank(uint8_t* ram, recomp_context* ctx) {
    directionalControls(ram,ctx,__func__,true);
}
void steer_digital(uint8_t* ram, recomp_context* ctx) {
    directionalControls(ram,ctx,__func__,false);
}
} // namespace recovered
