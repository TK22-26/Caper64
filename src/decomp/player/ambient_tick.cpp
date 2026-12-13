#include "script.hpp"

namespace recovered::player::script {
namespace {
struct ScriptActor {
    const Frame& frame;
    Memory mem;
    recomp_context& cpu;
    Address body, state;
    ScriptActor(const Frame& owner)
        : frame(owner),mem(owner.mem),cpu(owner.cpu),body(Word(cpu.r4)),state(Word(cpu.r5)) {}
    Word read(Word field) const {return mem.u32(state+field);}
    void write(Word field,Word value) const {mem.put32(state+field,value);}
    Address stack(Word field) const {return frame.sp+field;}
    Word call(Address target,std::initializer_list<Word> args={}) const {return frame.call(target,args);}
    void refresh() const {
        mem.put32(body+actor::transformValid,0);
        call(engine(0x8005B6D8),{body});
        call(engine(0x8005BA94),{body});
        mem.put32(body+0x48,0);
        call(engine(0x8005BA94),{body});
    }

    void runScript() const {
        cpu.r5=extend(body);
        if(read(8)) {
            const Word floor=read(local::floorId);
            call(0x80042520,{read(8),body,state,0,0,floor,0});
        }
    }

    void followPath() const {
        const Address path=state+local::path, position=stack(0x20), angles=stack(0x30);
        call(engine(0x80067008),{path,position,angles});
        mem.put32(body+actor::transformValid,0);
        mem.put32(body+actor::heading,mem.u32(angles+4));
        mem.put32(read(0x120)+0x6C,mem.u32(angles));
        for(unsigned axis=0;axis<3;++axis) {
            cpu.f0.fl=mem.f32(position+4*axis);
            const Word origin=read(0x54+4*axis);
            cpu.r3=extend(origin);
            mem.put32(body+actor::position+4*axis,origin+Word(TRUNC_W_S(cpu.f0.fl)));
        }
        if(read(local::completed)) {
            write(local::path,0);
            write(local::clip,0);
            refresh();
            return;
        }
        const Word finished=call(engine(0x80067240),{path});
        write(0x68,finished);
        if(finished) {
            const Word loop=read(0x10C);
            cpu.r2=1;
            if(!loop) write(local::completed,1);
        }
    }

    void collide(bool stationary) const {
        const Word layers=mem.u32(data(0x80084960));
        if(stationary) {
            mem.put32(body+0x20,0); mem.put32(body+0x1C,0); mem.put32(body+0x18,0);
        }
        call(engine(0x80069140),{body,data(0x80084958),layers,0x800434D8,stack(0x40)});
        call(0x80043638,{body,state});
    }

    void animate() const {
        const Address clip=read(local::clip);
        if(!clip) return;
        const Word speed=read(local::step);
        if(int32_t(speed)<0) {
            call(engine(0x8005F590),{state+local::joints,clip,read(local::frame)});
            mem.put32(body+actor::transformValid,0);
            const Word previous=read(local::frame)-1;
            write(local::frame,previous);
            cpu.r2=extend(previous);
            if(int32_t(previous)>=0) return;
            if(read(local::loop)) {
                const Word end=mem.u32(read(local::clip))-1;
                write(local::frame,end);
                cpu.r2=extend(end);
                return;
            }
        } else {
            call(entry::applyPose,{body,state+local::joints,read(local::clip),read(local::frame),0x80043190});
            mem.put32(body+actor::transformValid,0);
            const Word next=read(local::frame)+1;
            const Address active=read(local::clip);
            write(local::frame,next);
            const Word count=mem.u32(active);
            cpu.r3=extend(count);
            cpu.r2=next<count;
            if(cpu.r2) return;
            const Word loop=read(local::loop);
            if(loop) { write(local::frame,0); cpu.r2=extend(loop); return; }
        }
        write(local::clip,0);
        refresh();
    }

    bool accelerate() const {
        const Word stage=read(0xDC);
        cpu.r3=extend(stage);
        cpu.r2=int32_t(stage)<2;
        cpu.r5=1;
        switch(stage) {
        case 0: {
            const Word delay=read(0xA4);
            cpu.r3=extend(delay); cpu.r2=extend(delay-1);
            write(0xA4,delay-1);
            if(delay) return false;
            const Word duration=read(0xA8);
            cpu.r2=extend(duration);
            if(duration) {
                const int speed=int32_t(read(0xC4));
                if(speed==INT32_MIN && int32_t(duration)==-1) {
                    do_break(0x80043A84);
                    return false;
                }
                const Word step=Word(speed/int32_t(duration));
                cpu.r3=extend(step);
                write(0xC0,0); write(0xDC,1); write(0xC8,step);
            } else write(0xDC,2);
            return false;
        }
        case 1: {
            const Word remaining=read(0xA8);
            write(0xA8,remaining-1);
            if(remaining) {
                const Word speed=read(0xC0), increment=read(0xC8);
                cpu.r3=extend(increment);
                write(0xC0,speed+increment);
            } else {
                const Word maxSpeed=read(0xC4);
                cpu.r3=0;
                write(0xDC,2);
                write(0xC0,maxSpeed);
            }
            return true;
        }
        case 2: return true;
        default: return false;
        }
    }

    void playerTarget(Address out) const {
        if(!read(0x9C)) {
            const Address player=mem.u32(world::playerBody);
            const Word x=mem.u32(player+12), y=mem.u32(player+16), z=mem.u32(player+20);
            cpu.r3=extend(x);
            mem.put32(out,x); mem.put32(out+4,y); mem.put32(out+8,z);
            return;
        }
        const Address angle=stack(0x48), matrix=stack(0x98);
        const auto rotate=[&](Word yaw){
            mem.put32(angle,0); mem.put32(angle+8,0); mem.put32(angle+4,yaw);
            call(entry::rotate,{angle,matrix});
        };
        rotate(read(0xA0));
        mem.put32(out,0); mem.put32(out+4,0); mem.put32(out+8,read(0x9C));
        call(entry::transform,{matrix,out,out});
        rotate(mem.u32(mem.u32(world::playerBody)+actor::heading));
        call(entry::transform,{matrix,out,out});
        const Address player=mem.u32(world::playerBody);
        for(unsigned i=0;i<3;++i) {
            const Word offset=mem.u32(out+4*i), at=mem.u32(player+12+4*i);
            cpu.r3=extend(at);
            mem.put32(out+4*i,offset+at);
        }
    }

    // Probe the next step on the same floor. The chosen heading is computed
    // from the adjusted displacement returned by the collision routine.
    struct GroundPoint { Word x,z; };
    GroundPoint nextPosition(Address target) const {
        const Address vector=stack(0x88), delta=stack(0x78), result=stack(0x68);
        for(unsigned axis=0;axis<3;++axis) {
            const Word goal=mem.u32(target+4*axis), at=mem.u32(body+0x0C+4*axis);
            cpu.r3=extend(at);
            cpu.f0.fl=float(int32_t(goal-at));
            mem.putf(vector+4*axis,cpu.f0.fl);
        }
        call(engine(0x80056ACC),{vector,vector});
        const float dx=mem.f32(vector)*float(int32_t(read(0xC0)));
        mem.put32(delta+4,0);
        const float z=mem.f32(vector+8);
        mem.put32(delta,Word(TRUNC_W_S(dx)));
        cpu.f0.fl=z*float(int32_t(read(0xC0)));
        const Address mesh=mem.u32(world::floorMesh);
        mem.put32(delta+8,Word(TRUNC_W_S(cpu.f0.fl)));
        const Word radius=read(0x84), flags=read(0x7C);
        call(engine(0x8006580C),{mesh,read(local::floor),stack(0xD8),body+0x0C,delta,result,radius,flags});
        const Word x=whole(mem.u32(result))+mem.u32(body+0x0C);
        const Word dz=mem.u32(result+8);
        mem.put32(result,x);
        const Word nextZ=mem.u32(body+0x14)+whole(dz);
        mem.put32(result+8,nextZ);
        return {x,nextZ};
    }

    void aim() const {
        write(0xBC,read(0x88));
        const Address target=stack(0x58);
        playerTarget(target);
        const Word detour=call(0x80042A80,{read(local::floor),body+0x0C,target});
        const GroundPoint destination=detour ? GroundPoint{mem.u32(target),mem.u32(target+8)} : nextPosition(target);
        const Word goal=call(entry::angle,{-mem.u32(body+0x14),mem.u32(body+0x0C),-destination.z,destination.x});
        const Word heading=mem.u32(body+actor::heading)&0xFFF, duration=read(0x80);
        const Word delta=(-goal-heading)&0xFFF;
        write(0xB4,heading<<12);
        write(0xB8,duration);
        const int frames=int32_t(read(0x80));
        if(!frames) { do_break(delta>=2048 ? 0x80043D98 : 0x80043DDC); return; }
        const int signedTurn=delta>=2048 ? int(delta)-4096 : int(delta);
        write(0xB0,Word(signedTurn*4096/frames));
    }

    void steer(bool retreat) const {
        collide(false);
        const Word delay=read(0xBC);
        write(0xBC,delay-1);
        if(!delay) {
            if(retreat) call(0x80042E80,{body,state});
            else aim();
        }
        const Word frames=read(0xB8);
        write(0xB8,frames-1);
        cpu.r3=extend(frames);
        if(frames) {
            const Word yaw=read(0xB4), step=read(0xB0);
            cpu.r3=extend(step);
            write(0xB4,yaw+step);
            mem.put32(body+actor::heading,whole(yaw+step));
        }
        const Address direction=stack(retreat ? 0x68 : 0x48), matrix=stack(retreat ? 0xE0 : 0x98);
        const Word yaw=mem.u32(body+actor::heading);
        mem.put32(direction,0); mem.put32(direction+8,0); mem.put32(direction+4,yaw);
        call(entry::rotate,{direction,matrix});
        mem.put32(direction,0); mem.put32(direction+4,0); mem.put32(direction+8,-read(0xC0));
        call(entry::transformRun,{matrix,direction,body+actor::velocity});
    }

    void advance() const {
        const Word mode=read(local::mode);
        cpu.r3=extend(mode);
        cpu.r2=mode<5;
        switch(mode) {
        case 0:
            runScript();
            cpu.r2=extend(read(local::mode));
            if(cpu.r2) return;
            if(read(local::path)) followPath();
            else {
                cpu.r2=extend(read(local::floor));
                if(cpu.r2) collide(true);
            }
            animate();
            break;
        case 1:
            cpu.r3=extend(mem.u32(scene::screenMode));
            cpu.r2=3;
            if(cpu.r3!=3) {
                call(engine(0x8005B420));
                call(0x800493BC,{mem.u32(world::playerBody)});
                write(local::mode,0);
            }
            break;
        case 2:
            runScript();
            cpu.r2=2;
            if(read(local::mode)!=2) return;
            if(accelerate()) steer(false);
            animate();
            break;
        case 3: // Suspended scripts leave the selected dispatch slot in v0.
            cpu.r2=extend(data(0x800933B0)+4*mode);
            break;
        case 4:
            runScript();
            cpu.r3=extend(read(local::mode)); cpu.r2=4;
            if(cpu.r3!=4) return;
            steer(true);
            animate();
            break;
        }
    }
};
}
} // namespace recovered::player::script

namespace recovered {
void advance_script_actor(uint8_t* ram,recomp_context* ctx) {
    using namespace player;
    Frame frame(ram,ctx,__func__,0x138,0x120,{Frame::s3,Frame::ra,Frame::s4,Frame::s2,Frame::s1,Frame::s0});
    script::ScriptActor(frame).advance();
}
} // namespace recovered
