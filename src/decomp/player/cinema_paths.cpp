#include "cinema.hpp"

namespace recovered::player::cinema {
namespace {
double pathConstant(Memory mem,Address address) {
    return std::bit_cast<double>(uint64_t(load_doubleword(mem.ram,extend(address),0)));
}
}

// Open curves reserve control points at their ends. Cutscene records use
// indices relative to the first playable point, or -1 (last) / -2 (random).
Word Track::pathIndex(Address path,Word requested,bool last) {
    if(last) cpu.r3=extend(requested);
    if(requested==Word(-1)) {
        const Word count=mem.u32(path+4);
        if(last) {
            cpu.r3=extend(count);
            write(local::lastPoint,count-1);
        }
        const bool closed=(mem.u32(path)&1)!=0;
        const Word result=count-(closed ? 1 : 3);
        if(last && !closed) write(local::lastPoint,result);
        return result;
    }
    if(requested==Word(-2)) {
        const bool closed=(mem.u32(path)&1)!=0;
        Word result=call(randomIndex,{mem.u32(path+4)-(closed ? 0 : 2)});
        if(!closed) ++result;
        if(last) write(local::lastPoint,result);
        return result;
    }
    const bool closed=(mem.u32(path)&1)!=0;
    const Word index=requested+1;
    if(last) cpu.r3=extend(index);
    if(closed) return requested;
    if(last) write(local::lastPoint,index);
    const bool valid=int32_t(index)<mem.s32(path+4);
    if(last) {
        cpu.r3=valid;
        if(!valid) write(local::lastPoint,1);
    }
    return valid ? index : 1;
}

void Track::positionOnPath(Word offset,bool relative) {
    const Address angle=stack(0x78), position=stack(offset);
    call(engine(0x80067008),{mem.u32(stack(0xDC)),position,angle});
    if(read(0xC0)) mem.put32(body+actor::heading,mem.u32(angle+4));
    if(read(0xC4)) mem.put32(read(local::model)+0x6C,mem.u32(angle));
    for(unsigned i=0;i<3;++i) {
        cpu.f0.fl=mem.f32(position+4*i);
        const Word origin=relative ? read(local::origin+4*i) : 0;
        if(i==2) mem.put32(body+actor::transformValid,0);
        mem.put32(body+actor::position+4*i,origin+Word(TRUNC_W_S(cpu.f0.fl)));
    }
}

void Track::samplePath() {
    const Address key=name(pc()+4);
    const Address path=call(0x80042608,{mem.u32(pathDirectory),key});
    if(!path) return;
    const Address record=pc();
    cpu.f0.d=double(float(mem.u8(record+3)))/pathConstant(mem,data(0x80093488));
    const float fraction=float(cpu.f0.d);
    const Word requested=Word(mem.s8(record+1));
    cpu.r6=extend(requested);
    const Word index=pathIndex(path,requested);
    const Word axes=mem.u8(pc()+2);
    const Word yaw=Word(int32_t(axes<<24)>>28), pitch=(axes&8) ? Word(-1) : axes&15;
    cpu.f0.fl=0.1f;
    call(engine(0x80067418),{mem.u32(stack(0xDC)),path,index,std::bit_cast<Word>(fraction),
                             1,0,std::bit_cast<Word>(0.1f),yaw,pitch});
    positionOnPath(0x98,false);
    write(local::path,0);
}

void Track::startPath() {
    const Address clipName=pc()+32;
    const Address animation=call(entry::findClip,{mem.u32(world::archive),clipName});
    const Address paths=mem.u32(pathDirectory), pathName=pc()+16;
    write(local::clip,animation);
    const Address path=call(0x80042608,{paths,pathName});
    if(!path) return;
    const Address label=pc()+48;
    const Address point=call(namedPoint,{mem.u32(scene::geometry),label});
    cpu.r6=extend(point);
    if(point) copyVector(mem,state+local::origin,point+0x28);
    else clearVector(mem,state+local::origin);

    const Address motion=pc(), rateField=pc()+12, clip=read(local::clip);
    write(0x38,0);
    write(0x3C,0);
    const Word speed=Word(mem.s8(motion+6));
    const Address poses=pc();
    write(local::speed,speed);
    const Word pose=Word(mem.s8(poses+7));
    cpu.r5=extend(pose);
    cpu.r6=extend(speed);
    if(clip) {
        switch(int32_t(pose)) {
        case -1: write(local::frame,int32_t(speed)<0 ? mem.u32(clip)-1 : 0); break;
        case -2: write(local::frame,call(randomIndex,{mem.u32(clip)-1})); break;
        case -3: write(local::frame,(mem.u32(clip)-1)/2); break;
        case -4: if(read(local::frame)>=mem.u32(clip)) write(local::frame,0); break;
        default: {
            const Address active=read(local::clip);
            write(local::frame,pose);
            if(pose>=mem.u32(active)) write(local::frame,0);
            break;
        }
        }
    }
    const Address first=pc(), options=pc();
    const Word requested=Word(mem.s8(first+1));
    write(local::loop,1);
    const Word fraction=mem.u16(options+8);
    const double divisor=pathConstant(mem,data(0x80093478));
    const float progress=float(double(float(fraction))/divisor);
    write(local::lastPoint,Word(mem.s8(options+2)));
    const Word stop=mem.u16(options+10);
    cpu.r5=extend(stop);
    cpu.f0.d=double(float(stop))/divisor;
    cpu.f0.fl=float(cpu.f0.d);
    mem.putf(state+0x10,cpu.f0.fl);
    const Word index=pathIndex(path,requested);
    pathIndex(path,read(local::lastPoint),true);
    const Word fixedRate=mem.u32(rateField);
    double rate=double(int32_t(fixedRate));
    if(int32_t(fixedRate)<0) {
        cpu.f0.d=pathConstant(mem,data(0x80093480));
        rate+=cpu.f0.d;
    }
    cpu.f0.fl=4096.0f;
    const Word step=std::bit_cast<Word>(float(rate)/4096.0f);
    const bool skip=skipping();
    if(skip && !(mem.u32(path)&1)) {
        const Word count=mem.u32(path+4);
        if(int32_t(read(local::lastPoint))>=int32_t(count-2)) write(local::lastPoint,count-3);
    }
    const Word direction=Word(mem.s8(pc()+3)), yaw=Word(mem.s8(pc()+4));
    const Address command=pc(), track=skip ? mem.u32(stack(0xDC)) : state+local::path;
    const Word pitch=Word(mem.s8(command+5));
    call(engine(0x80067418),{track,path,skip ? read(local::lastPoint) : index,
                             skip ? read(0x10) : std::bit_cast<Word>(progress),direction,0,step,yaw,pitch});
    if(skip) positionOnPath(0x88,true);
    else wait(Phase::path);
}
} // namespace recovered::player::cinema
