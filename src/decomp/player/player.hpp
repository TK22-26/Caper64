#pragma once
#include "bridge.hpp"
#include <array>
#include <initializer_list>

namespace recovered::player {
using Word = uint32_t;
using Address = uint32_t;

// Guest pointers refer to RDRAM. Keep the 32-bit additions, rotations and
// fixed-point operations in their native modular arithmetic.
constexpr Word whole(Word fixed) { return Word(int32_t(fixed) / 4096); }
constexpr Word idlePeriod = 1350;

namespace world {
constexpr Address pad             = revision(0x800BFAF0, 0x800BFB50);
constexpr Address previousButtons = revision(0x800BAF60, 0x800BAFC0);
constexpr Address controlStyle    = revision(0x80086E78, 0x80086ED8);
constexpr Address courage         = revision(0x800BAF94, 0x800BAFF4);
constexpr Address playerBody      = revision(0x800BBA20, 0x800BBA80);
constexpr Address archive         = revision(0x800C0D28, 0x800C0D88);
constexpr Address actorList       = revision(0x800BBAB8, 0x800BBB18);
constexpr Address floorMesh       = revision(0x800B2F10, 0x800B2F70);
constexpr Address activeCamera    = revision(0x800C0268, 0x800C02C8);
constexpr Address projection      = revision(0x800BB790, 0x800BB7F0);
constexpr Address lens            = revision(0x800BB7E8, 0x800BB848);
constexpr Address modelNames      = revision(0x80093550, 0x800935B0);
constexpr Address interactionBox  = revision(0x80084930, 0x80084990);
}

namespace entry {
constexpr Address applyPose      = revision(0x8005F054, 0x8005F0A4);
constexpr Address angle          = revision(0x8005E570, 0x8005E5C0);
constexpr Address rotate         = revision(0x80058A20, 0x80058A70);
constexpr Address transform      = revision(0x800577F0, 0x80057840);
constexpr Address transformRun   = revision(0x80057930, 0x80057980);
constexpr Address squareAxes     = revision(0x800577B0, 0x80057800);
constexpr Address findModel      = revision(0x8005FF48, 0x8005FF98);
constexpr Address findClip       = revision(0x80060218, 0x80060268);
constexpr Address attachModel    = revision(0x80060590, 0x800605E0);
constexpr Address newActor       = revision(0x8005AF7C, 0x8005AFCC);
constexpr Address enableActor    = revision(0x8005BC00, 0x8005BC50);
constexpr Address releaseActor   = revision(0x8005B10C, 0x8005B15C);
constexpr Address findFloor      = revision(0x80066810, 0x80066860);
constexpr Address project        = revision(0x80063220, 0x80063270);
constexpr Address playSound      = 0x80039E98;
constexpr Address updateCamera   = 0x80049AF0;
constexpr Address advanceAction  = 0x80049B78;
constexpr Address defaultContact = 0x80049E88;
constexpr Address movePlayer     = 0x80049E90;
constexpr Address contact        = 0x8004A134;
constexpr Address analog         = 0x8004A170;
constexpr Address tank           = 0x8004A468;
constexpr Address digital        = 0x8004A92C;
constexpr Address steer          = 0x8004AE88;
constexpr Address act            = 0x8004AF00;
constexpr Address update         = 0x8004B3A8;
}

namespace actor {
constexpr Word position = 0x0C, velocity = 0x18, angles = 0x24, heading = 0x28;
constexpr Word scale = 0x30, size = 0x3C, transformValid = 0x44;
constexpr Word suspended = 0x6C, contact = 0x90, state = 0xA4;
}

// These are offsets in the extension attached to the actor. The guest may
// pass that block separately. In particular, the callbacks take both pointers.
namespace state {
constexpr Word item = 0x00, eye = 0x04, camera = 0x10, floor = 0x50;
constexpr Word timer = 0x54, zoomStep = 0x58, itemStep = 0x5C, scaleStep = 0x68;
constexpr Word screenHeight = 0x6C, steeringYaw = 0x70, cameraYaw = 0x74;
constexpr Word floorId = 0x80, action = 0x84, frame = 0x88, pace = 0x8C;
constexpr Word cooldown = 0x90, idleTimer = 0x94, lock = 0x98, waitForNeutral = 0x9C;
constexpr Word animate = 0xA0, finishOnWrap = 0xA4, clip = 0xA8;
constexpr Word reverse = 0xAC, rest = 0xB0, hurt = 0xB4, hurtWeak = 0xB8;
constexpr Word run = 0xBC, idleA = 0xC0, idleB = 0xC4, pickupLow = 0xC8;
constexpr Word pickupHigh = 0xCC, walk = 0xD0, trigger = 0xD4;
constexpr Word shadow = 0xD8, joints = 0xDC, pickupJoint = 0x18C, returnJoint = 0x1D0;
}
namespace floor {
constexpr Word id = 0x70, camera = 0x74;
}
enum class Action : Word {
    normal, narrowView, pickUp, bringForward, inspect, putBack, widenView,
    soundCue, hold, holdAlternate
};

// The original o32 calls can share scratch data with their callers. Keep the
// actual stack footprint and save locations as well as the argument registers.
// Only explicitly passed arguments change. Unused argument registers may still
// be read by older callbacks with a different signature.
struct Frame {
    enum Saved { s0, s1, s2, s3, s4, s5, s6, s7, fp, ra };
    Memory mem;
    CpuContext& cpu;
    const Address sp;
private:
    const Word bytes;
    const Word firstSave;
    const unsigned count;
    std::array<gpr*,10> registers;
public:
    Frame(uint8_t* ram, CpuContext* ctx, const char* name, Word size,
          Word saveOffset, std::initializer_list<Saved> order)
        : mem{ram,name}, cpu(*ctx), sp(Word(ctx->r29)-size), bytes(size),
          firstSave(saveOffset), count(unsigned(order.size())),
          registers{&cpu.r16,&cpu.r17,&cpu.r18,&cpu.r19,&cpu.r20,&cpu.r21,&cpu.r22,&cpu.r23,&cpu.r30,&cpu.r31} {
        cpu.r29 = extend(sp);
        for(auto reg : order) {
            const auto index = reg == ra ? count-1 : unsigned(reg);
            mem.put32(sp + firstSave + 4*index, Word(*registers[reg]));
        }
    }
    Frame(const Frame&) = delete;
    // A guest worker parked in its terminal loop keeps its caller frame.
    bool suspended=false;
    ~Frame() {
        if(suspended) return;
        for(unsigned i=count; i>0; --i) {
            auto& value = i==count ? cpu.r31 : *registers[i-1];
            value = extend(mem.u32(sp + firstSave + 4*(i-1)));
        }
        cpu.r29 = extend(sp+bytes);
    }
    Word call(Address routine, std::initializer_list<Word> args = {}) const {
        gpr* slots[] = {&cpu.r4,&cpu.r5,&cpu.r6,&cpu.r7};
        unsigned i = 0;
        for(auto arg : args) {
            if(i<4) *slots[i] = extend(arg);
            else mem.put32(sp + 4*i, arg);
            ++i;
        }
        invoke(routine,mem.ram,&cpu);
        return Word(cpu.r2);
    }
};

// Six even-numbered FPRs are callee-saved under the o32 convention.
// Keep the single 64-bit stack writes and paired loads used by this host.
struct FloatingFrame {
    const Frame& frame;
    Address base;
    unsigned count;
    std::array<fpr*,6> pairs;
    FloatingFrame(const Frame& caller,Word offset,unsigned n)
        : frame(caller),base(frame.sp+offset),count(n),
          pairs{&frame.cpu.f20,&frame.cpu.f22,&frame.cpu.f24,&frame.cpu.f26,&frame.cpu.f28,&frame.cpu.f30} {
        for(unsigned i=count; i>0; --i)
            scooby_memory_write(frame.mem.ram,extend(base+8*(i-1)),8,pairs[i-1]->u64,__func__);
    }
    ~FloatingFrame() {
        for(unsigned i=count; i>0; --i)
            pairs[i-1]->u64=load_doubleword(frame.mem.ram,extend(base+8*(i-1)),0);
    }
};

inline void pollPad(const Frame& frame) {
    // Preserve the paired unaligned accesses to the six-byte pad record.
    const gpr pad = extend(world::pad), prev = extend(world::previousButtons);
    const auto ram = frame.mem.ram;
    const gpr first = do_lwr(ram,do_lwl(ram,0,0,pad),3,pad);
    const auto tail = frame.mem.u16(world::pad+4);
    do_swl(ram,0,prev,first);
    do_swr(ram,3,prev,first);
    frame.mem.put16(world::previousButtons+4,tail);
    frame.call(revision(0x800556FC,0x8005574C),{world::pad});
}

struct Coordinates { Word x,y,z; };

inline Coordinates transferPosition(Memory mem, Address dst, Address src) {
    const Coordinates value{mem.u32(src),mem.u32(src+4),mem.u32(src+8)};
    mem.put32(dst,value.x);
    mem.put32(dst+4,value.y);
    mem.put32(dst+8,value.z);
    return value;
}

inline Word copyVector(Memory mem, Address dst, Address src) {
    return transferPosition(mem,dst,src).y;
}

inline void clearVector(Memory mem, Address dst) {
    for(unsigned i=0; i<3; ++i) mem.put32(dst+4*i,0);
}

struct Player {
    Address body, data;

    void restPose(const Frame& frame) const {
        frame.call(entry::applyPose, {body, data+state::joints, frame.mem.u32(data+state::rest), 0, 0});
    }

    // Direction from the camera target to the eye, in the engine's signed
    // 16-bit angle convention. Only the lower half of the helper result matters.
    static Word viewYaw(const Frame& frame, Address camera) {
        const auto mem = frame.mem;
        const Word angle = frame.call(entry::angle, {
            -mem.u32(camera+0x18), mem.u32(camera+0x10),
            -mem.u32(camera+0x24), mem.u32(camera+0x1C)});
        return -Word(int16_t(angle));
    }
};
} // namespace recovered::player
