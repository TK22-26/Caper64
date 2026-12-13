#include "player.hpp"

namespace recovered {
using namespace player;
namespace {
constexpr Address inspectMode = revision(0x800BAFB4,0x800BB014);
constexpr Address inspectSource = revision(0x800BB460,0x800BB4C0);
constexpr Address inspectTarget = revision(0x800B3224,0x800B3284);
constexpr Address inspectItem = revision(0x800B5818,0x800B5878);
constexpr Address actionLatch = revision(0x800BB110,0x800BB170);
constexpr Word buttonA = 0x8000;

struct ActionStep {
    const Frame& frame;
    Memory mem;
    Address body, data;

    // Each lookup is an observable guest load, even when the same handle
    // was used for the preceding coordinate. Keep the o32 polling cadence.
    Address item() const { return mem.u32(data+state::item); }

    void go(Action next, Word ticks) const {
        mem.put32(data+state::action,Word(next));
        mem.put32(data+state::timer,ticks);
    }

    void interact(bool controllable) const {
        auto& cpu = frame.cpu;
        constexpr auto overlap = revision(0x80069140,0x80069190);
        frame.call(overlap,{body,world::interactionBox,mem.u32(world::interactionBox+16),
                            entry::contact,frame.sp+0x28});
        cpu.r4 = extend(body);
        if(!mem.u32(world::courage)) {
            cpu.r2 = 0;
            return;
        }

        frame.call(entry::movePlayer,{body,data,Word(controllable)});
        if(!controllable) {
            clearVector(mem,body+actor::velocity);
            return;
        }
        cpu.r4 = extend(body);
        cpu.r2 = extend(mem.u32(data+state::action));
        if(cpu.r2) return;

        frame.call(entry::steer,{body,data});
        const Word ticks = mem.u32(data+state::idleTimer)-1;
        mem.put32(data+state::idleTimer,ticks);
        cpu.r2 = extend(ticks);
        if(ticks) return;

        mem.put32(data+state::idleTimer,idlePeriod);
        mem.put32(data+state::animate,1);
        mem.put32(data+state::finishOnWrap,1);
        mem.put32(data+state::frame,0);
        const auto choice = frame.call(revision(0x80068CD4,0x80068D24),{1});
        const Address clip = mem.u32(data+(choice ? state::idleA : state::idleB));
        mem.put32(data+state::clip,clip);
        cpu.r2 = extend(clip);
    }

    // The first half of the pickup animation reaches towards the item.
    // Starting at its midpoint the item follows the hand joint.
    void midpoint(bool followHand) const {
        auto& cpu = frame.cpu;
        const Word sound = followHand ? 0x6B : mem.u32(data+state::timer);
        if(!followHand && int32_t(sound)<0) return;

        if(followHand) {
            const Word halfway = mem.u32(mem.u32(data+state::clip))/2;
            if(mem.u32(data+state::frame)>=halfway) {
                const Address hand = mem.u32(data+state::pickupJoint);
                for(Word i=0; i<12; i+=4) {
                    const Word coordinate = whole(mem.u32(hand+0xC4+i));
                    mem.put32(item()+actor::position+i,coordinate);
                }
                mem.put32(item()+actor::transformValid,0);
            }
        }
        const Word middle = mem.u32(mem.u32(data+state::clip))/2;
        const Word index = mem.u32(data+state::frame);
        cpu.r2 = extend(middle);
        cpu.r3 = extend(index);
        if(index==middle) frame.call(entry::playSound,{body,sound,0,4096});
    }

    void zoom(bool restore) const {
        const Word step = mem.u32(data+state::zoomStep);
        const Word fixed = mem.u32(data+state::screenHeight) + (restore ? step : -step);
        mem.put32(data+state::screenHeight,fixed);
        const int height = int32_t(fixed+2048)/4096;
        if(!height) {
            do_break(0x8004B27C);
            return;
        }
        const Word gap = 240-Word(height);
        const Word top = Word(int32_t(gap)/2);
        frame.cpu.r3 = gap >> 31;
        frame.call(entry::project,{mem.u32(world::lens),Word(0x140000/height),
            mem.u32(world::lens+4),mem.u32(world::lens+8),480,Word(height),0,top,world::projection});
    }

    void moveItem(bool scale) const {
        Word delta = 0;
        for(Word i=0; i<12; i+=4) {
            delta = whole(mem.u32(data+state::itemStep+i));
            const Address component = item()+actor::position+i;
            mem.put32(component,mem.u32(component)+delta);
        }
        if(scale) {
            for(Word i=0; i<12; i+=4) {
                delta = whole(mem.u32(data+state::scaleStep));
                const Address component = item()+actor::scale+i;
                mem.put32(component,mem.u32(component)-delta);
            }
        }
        mem.put32(item()+actor::transformValid,0);
        frame.cpu.r3 = extend(delta);
    }

    void timed(Action action) const {
        auto& cpu = frame.cpu;
        if(!mem.u32(data+state::timer)) {
            frame.call(entry::advanceAction,{body,data});
            return;
        }
        switch(action) {
        case Action::narrowView:
        case Action::widenView: zoom(action==Action::widenView); break;
        case Action::bringForward:
        case Action::putBack: moveItem(action==Action::bringForward); break;
        case Action::inspect: {
            const Address spinning = item();
            mem.put32(spinning+actor::heading,mem.u32(spinning+actor::heading)+100);
            mem.put32(item()+actor::transformValid,0);
            cpu.r3 = extend(spinning);
            break;
        }
        default: return;
        }
        const Word ticks = mem.u32(data+state::timer)-1;
        mem.put32(data+state::timer,ticks);
        cpu.r2 = extend(ticks);
        if(action==Action::inspect) {
            // A held while the item first appears must not dismiss it.
            cpu.r2 = mem.u16(world::pad) & buttonA;
            if(cpu.r2 && !(mem.u16(world::previousButtons)&buttonA))
                frame.call(entry::advanceAction,{body,data});
        }
    }

    void startPickup() const {
        const Address pickup = item();
        mem.put32(data+state::action,Word(Action::pickUp));
        mem.put32(data+state::animate,1);
        mem.put32(data+state::finishOnWrap,1);
        const Word waist = mem.u32(body+actor::position+4) + mem.u32(body+actor::size)/4;
        const bool low = mem.s32(pickup+actor::position+4) < int32_t(waist);
        const Address clip = mem.u32(data+(low ? state::pickupLow : state::pickupHigh));
        mem.put32(data+state::clip,clip);
        mem.put32(data+state::frame,0);
        frame.cpu.r2 = extend(clip);
        frame.cpu.r3 = low;
    }

    void startApproach() const {
        go(Action::bringForward,8);
        const Address target = frame.sp+0x10;
        mem.put32(target,0);
        mem.put32(target+4,0);
        mem.put32(target+8,-(mem.u32(world::lens+4)+mem.u32(item()+actor::size)));
        frame.call(entry::transform,{mem.u32(world::activeCamera),target,target});
        const Address camera = mem.u32(world::activeCamera);
        const Word x = mem.u32(target)+whole(mem.u32(camera+0x30));
        mem.put32(target,x);
        for(Word i=4; i<12; i+=4)
            mem.put32(target+i,mem.u32(target+i)+whole(mem.u32(camera+0x30+i)));

        // 12 fractional bits divided by the eight frames of travel.
        for(Word i=0; i<12; i+=4) {
            const Word position = i==0 ? x : mem.u32(target+i);
            const Word step = (position-mem.u32(item()+actor::position+i))<<9;
            if(i==8) mem.put32(data+state::scaleStep,0);
            mem.put32(data+state::itemStep+i,step);
        }
        const Word size = mem.u32(item()+actor::size);
        if(size>150)
            mem.put32(data+state::scaleStep,(4096-(150*4096)/size)<<9);
        for(Word i=0; i<12; i+=4) mem.put32(item()+actor::angles+i,0);
        const Address pickedUp = item();
        mem.put32(pickedUp+0xA0,4096);
        frame.cpu.r2 = 4096;
        frame.cpu.r3 = extend(pickedUp);
    }

    void startInspection() const {
        const Address detail = mem.u32(data+state::item)+0xCC;
        go(Action::inspect,450);
        mem.put32(inspectMode,2);
        mem.put32(inspectItem,detail);
        mem.put32(inspectTarget,mem.u32(inspectSource));
        frame.cpu.r2 = 2;
        frame.cpu.r3 = extend(detail);
    }

    void startReturn() const {
        const Address hand = mem.u32(data+state::returnJoint);
        go(Action::putBack,8);
        mem.put32(inspectMode,0);
        for(Word i=0; i<12; i+=4) {
            const Word target = whole(mem.u32(hand+0xC4+i));
            const Word origin = mem.u32(item()+actor::position+i);
            const Word step = (target-origin)<<9;
            mem.put32(data+state::itemStep+i,step);
            frame.cpu.r2 = extend(step);
            frame.cpu.r3 = extend(origin);
        }
    }

    void startZoomOut() const {
        go(Action::widenView,12);
        mem.put32(data+state::zoomStep,5*4096);
        mem.put32(data+state::screenHeight,180*4096);
        frame.cpu.r3 = extend(180*4096);
        frame.call(0x80047BD8,{mem.u32(data+state::item)+0xCC});
        frame.call(entry::releaseActor,{mem.u32(data+state::item)});
    }
};
} // namespace

void run_player_action(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x40,0x30,{Frame::s0,Frame::ra,Frame::s1});
    ActionStep step{frame,frame.mem,Word(ctx->r4),Word(ctx->r5)};
    ctx->r16 = extend(step.data);
    ctx->r17 = extend(step.body);
    const Word action = step.mem.u32(step.data+state::action);
    ctx->r3 = extend(action);
    ctx->r2 = 0;
    if(action>9) return;
    ctx->r2 = extend(revision(0x80093528,0x80093588)+4*action);
    switch(Action(action)) {
    case Action::normal: step.interact(true); break;
    case Action::hold:
    case Action::holdAlternate: step.interact(false); break;
    case Action::pickUp: step.midpoint(true); break;
    case Action::soundCue: step.midpoint(false); break;
    default: step.timed(Action(action)); break;
    }
}

void advance_player_action(uint8_t* ram, recomp_context* ctx) {
    Frame frame(ram,ctx,__func__,0x28,0x20,{Frame::s0,Frame::ra});
    ActionStep step{frame,frame.mem,Word(ctx->r4),Word(ctx->r5)};
    ctx->r16 = extend(step.data);
    const Word action = step.mem.u32(step.data+state::action);
    ctx->r3 = extend(action);
    ctx->r2 = extend(action<<2);
    if(action>8) return;
    ctx->r2 = extend(revision(0x800934F0,0x80093550)+4*action);
    switch(Action(action)) {
    case Action::narrowView: step.startPickup(); break;
    case Action::pickUp: step.startApproach(); break;
    case Action::bringForward: step.startInspection(); break;
    case Action::inspect: step.startReturn(); break;
    case Action::putBack: step.startZoomOut(); break;
    case Action::widenView:
    case Action::soundCue:
        step.mem.put32(step.data+state::action,0);
        frame.call(revision(0x8005B420,0x8005B470));
        step.mem.put32(actionLatch,0);
        break;
    case Action::hold: step.mem.put32(step.data+state::action,0); break;
    default: break;
    }
}
} // namespace recovered
