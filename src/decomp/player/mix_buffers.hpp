#pragma once
#include "scene.hpp"

namespace recovered::player::mix {
using scene::engine;
using scene::data;
constexpr Address driver=data(0x80090604);
constexpr Address insert=engine(0x800752AC), remove=engine(0x800752CC);
constexpr Address reserve=engine(0x80071078), queue=engine(0x8006EF18);
constexpr Address heapAlloc=engine(0x80075340), physical=engine(0x80076190);
constexpr Word samples=184, bufferBytes=2*samples;
namespace delay {
constexpr Word base=0x14, cursor=0x18, length=0x1C, sections=0x20, count=0x24;
}
namespace tap {
constexpr Word input=0, output=4, feedForward=8, feedBack=10, gain=12;
constexpr Word rate=16, offset=24, depth=28, filter=32, resampler=36, size=40;
}
namespace bus {
constexpr Word players=0, freeList=4, playing=12, retired=20, nextUpdate=28, clock=32;
constexpr Word newDMA=36, heap=40, updates=44, output=48, aux=52, voices=56;
constexpr Word rate=64, blockSize=68, destination=72;
}

struct Mixer {
    const Frame& frame;
    Memory mem;
    recomp_context& cpu;
    explicit Mixer(const Frame& owner):frame(owner),mem(owner.mem),cpu(owner.cpu) {}
    Address base() const {return mem.u32(driver);}
    Word call(Address function,std::initializer_list<Word> args={}) const {return frame.call(function,args);}
    void command(Address& list,Word instruction,Word parameter) const {
        mem.put32(list,instruction); mem.put32(list+4,parameter); list+=8;
    }
    double constant(Address address) const {
        return std::bit_cast<double>(uint64_t(load_doubleword(mem.ram,extend(address),0)));
    }
};
} // namespace recovered::player::mix
