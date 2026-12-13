#include "cinema.hpp"
#include "script.hpp"

namespace recovered::player::cinema {
namespace {
// A waiting track returns true when its script should run again during the
// current actor tick. Motion and dialogue can span many calls.
struct Playback : Track {
    using Track::Track;
    bool ready() const {
        write(local::phase,Word(Phase::ready));
        return true;
    }

    bool animate(bool clearTransform) {
        const Address clip=read(local::clip);
        if(!clip) return false;
        if(int32_t(read(local::speed))<0) {
            call(engine(0x8005F590),{state+local::joints,clip,read(local::frame)});
            if(clearTransform) mem.put32(body+actor::transformValid,0);
            const Word prior=read(local::frame)-1;
            write(local::frame,prior);
            if(int32_t(prior)>=0) return false;
            if(read(local::loop)) {
                write(local::frame,mem.u32(read(local::clip))-1);
                return false;
            }
        } else {
            call(entry::applyPose,{body,state+local::joints,read(local::clip),read(local::frame),0x80044EBC});
            mem.put32(body+actor::transformValid,0);
            const Word next=read(local::frame)+1;
            const Address current=read(local::clip);
            write(local::frame,next);
            const Word count=mem.u32(current);
            cpu.r3=extend(count);
            if(next<count) return false;
            if(read(local::loop)) {
                write(local::frame,0);
                return false;
            }
        }
        ready();
        write(local::clip,0);
        return true;
    }

    bool moveOneStep() {
        const Word remaining=read(0x6C);
        if(int32_t(remaining)<=0) return ready();
        write(0x6C,remaining-1);
        for(unsigned i=0;i<3;++i) {
            const Word at=read(local::fixedPosition+4*i);
            const Word step=mem.u32(body+actor::velocity+4*i);
            cpu.r3=extend(step);
            write(local::fixedPosition+4*i,at+step);
        }
        for(unsigned i=0;i<3;++i)
            mem.put32(body+actor::position+4*i,whole(read(local::fixedPosition+4*i)));
        mem.put32(body+actor::transformValid,0);
        return animate(false);
    }

    bool updateLens() {
        const Word remaining=read(0x64);
        cpu.r3=extend(remaining-1);
        if(!remaining) return ready();
        const Word height=read(0x60)+read(0x68);
        write(0x64,remaining-1);
        write(0x60,height);
        const int rows=int32_t(height)/65536;
        if(!rows) { do_break(0x80046E68); return false; }
        cpu.r3=rows>240;
        call(entry::project,{mem.u32(world::lens),Word(0x140000/rows),mem.u32(world::lens+4),
                             mem.u32(world::lens+8),480,Word(rows),0,Word((240-rows)/2),world::projection});
        return false;
    }

    bool reachedPoint() {
        const bool forward=int32_t(read(0xCC))>0;
        const int now=int32_t(read(0xC8)), stop=int32_t(read(local::lastPoint));
        cpu.r3=extend(Word(stop));
        if(now!=stop) return forward ? now>stop : now<stop;
        const float fraction=mem.f32(state+0xB8);
        cpu.f0.fl=mem.f32(state+0x10);
        return forward ? cpu.f0.fl<=fraction : fraction<=cpu.f0.fl;
    }

    bool stepPath() {
        bool finished=false;
        if(read(local::path)) {
            const Address position=stack(0x38), angles=stack(0x28), path=state+local::path;
            call(engine(0x80067008),{path,position,angles});
            if(read(0xC0)) mem.put32(body+actor::heading,mem.u32(angles+4));
            if(read(0xC4)) mem.put32(read(local::model)+0x6C,mem.u32(angles));
            for(unsigned i=0;i<3;++i) {
                cpu.f0.fl=mem.f32(position+4*i);
                const Word base=read(local::origin+4*i);
                cpu.r3=extend(base);
                if(i==2) mem.put32(body+actor::transformValid,0);
                mem.put32(body+actor::position+4*i,base+Word(TRUNC_W_S(cpu.f0.fl)));
            }
            if(read(0x3C)) {
                write(0x3C,0);
                write(local::path,0);
                write(local::clip,0);
                finished=ready();
            } else {
                const Word end=call(engine(0x80067240),{path});
                write(0x38,end);
                if(end) write(0x3C,1);
                else if(reachedPoint()) { write(0x38,1); write(0x3C,1); }
            }
        }
        return animate(false) || finished;
    }

    void moveItem() {
        for(unsigned i=0;i<3;++i) {
            const Word delta=whole(read(0x48+4*i));
            const Address at=read(0x14)+actor::position+4*i;
            mem.put32(at,mem.u32(at)+delta);
            cpu.r3=extend(delta);
        }
        mem.put32(read(0x14)+actor::transformValid,0);
        write(0x54,read(0x54)-1);
    }

    void returnItem() {
        const Address actor=read(0x1C), item=read(0x14);
        write(0xA0,4);
        write(0x54,6);
        const auto step=[](Word distance) {return Word(int32_t(distance<<12)/6);};
        const Word dx=mem.u32(actor+0x0C)-mem.u32(item+0x0C);
        const Address receiver=read(0x1C);
        write(0x48,step(dx));
        const Word height=Word(mem.s32(receiver+0x3C)/2);
        const Address held=read(0x14);
        const Word dy=mem.u32(receiver+0x10)+height-mem.u32(held+0x10);
        const Address dest=read(0x1C), object=read(0x14);
        write(0x4C,step(dy));
        const Word z=mem.u32(dest+0x14), start=mem.u32(object+0x14);
        cpu.r3=extend(start);
        mem.put32(scene::screenMode,0);
        write(0x50,step(z-start));
    }

    bool showObject() {
        const Word stage=read(0xA0);
        cpu.r5=3;
        switch(stage) {
        case 2:
            if(read(0x54)) moveItem();
            else {
                const Address clues=mem.u32(data(0x800B33EC));
                cpu.r3=extend(clues);
                write(0xA0,3);
                write(0x54,450);
                mem.put32(scene::screenMode,2);
                mem.put32(data(0x800B3224),clues);
            }
            break;
        case 3:
            if(read(0x54)) {
                const Address item=read(0x14);
                cpu.r3=extend(item);
                mem.put32(item+actor::heading,mem.u32(item+actor::heading)+100);
                mem.put32(read(0x14)+actor::transformValid,0);
                write(0x54,read(0x54)-1);
                if((mem.u16(world::pad)&0x8000) && !(mem.u16(world::previousButtons)&0x8000))
                    write(0x54,0);
            } else returnItem();
            break;
        case 4:
            if(read(0x54)) moveItem();
            else {
                const Address item=read(0x14);
                ready();
                call(entry::releaseActor,{item});
                write(0x14,0);
                return true;
            }
        }
        return false;
    }

    bool skipToEnd() {
        const Word stage=read(0xA0);
        cpu.r3=extend(stage);
        if(stage!=5) return true;
        if(mem.u32(script::fadeTicks)) return false;
        mem.put32(body+0x0C,read(local::origin));
        mem.put32(body+0x10,read(local::origin+4));
        const Word z=read(local::origin+8);
        mem.put32(body+actor::transformValid,0);
        mem.put32(body+0x14,z);
        write(0xA0,0);
        return true;
    }

    bool update() {
        const Phase phase=Phase(read(local::phase));
        cpu.r3=extend(Word(phase)-2);
        switch(phase) {
        case Phase::play: case Phase::looping: return animate(true);
        case Phase::walk: return moveOneStep();
        case Phase::hold: {
            const Word time=read(local::counter);
            if(!time) return ready();
            write(local::counter,time-1);
            return false;
        }
        case Phase::fade: return !mem.u32(script::fadeTicks) && ready();
        case Phase::waitForFade:
            if(!mem.u32(script::fadeTicks)) {
                ready();
                mem.put32(data(0x800C1568),1);
            }
            return false;
        case Phase::zoom: return updateLens();
        case Phase::dialogue:
            cpu.r3=extend(mem.u32(scene::screenMode));
            return cpu.r3!=3 && ready();
        case Phase::path: return stepPath();
        case Phase::audio: return !call(engine(0x8006A1A8),{read(local::sound)}) && ready();
        case Phase::showItem: return showObject();
        case Phase::skip: return skipToEnd();
        default: return false;
        }
    }
};
}
} // namespace recovered::player::cinema

namespace recovered {
void advance_cutscene_track(uint8_t* ram,recomp_context* ctx) {
    using namespace player;
    Frame frame(ram,ctx,__func__,0x60,0x48,{Frame::s0,Frame::ra,Frame::s3,Frame::s2,Frame::s1});
    ctx->r2=cinema::Playback(frame).update();
}
} // namespace recovered
