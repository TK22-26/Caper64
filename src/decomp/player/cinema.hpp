#pragma once
#include "scene.hpp"

namespace recovered::player::cinema {
using scene::data;
using scene::engine;
enum class Phase : Word {
    done=0, ready=1, play=2, walk=3, hold=5, synchronize=6, fade=7,
    waitForFade=8, zoom=9, dialogue=10, path=11, audio=12, showItem=13, looping=14, skip=15
};
namespace local {
constexpr Word origin=0x20, fixedPosition=0x2C, loop=0x40, sound=0x58, lastPoint=0x5C;
constexpr Word speed=0x78, frame=0x7C, clip=0x80, director=0x84;
constexpr Word phase=0xA4, counter=0xA8, script=0xAC, path=0xB0;
constexpr Word shadow=0xE0, model=0xE4, joints=0xE8;
}
constexpr Address namedPoint=engine(0x800669CC), randomIndex=engine(0x80068CD4);
constexpr Address pathDirectory=data(0x800C065C);

struct Track {
    const Frame& frame;
    Memory mem;
    recomp_context& cpu;
    Address body, state;
    bool paused=false;
    Track(const Frame& owner)
        : frame(owner),mem(owner.mem),cpu(owner.cpu),body(Word(cpu.r4)),state(Word(cpu.r5)) {}

    Word read(Word field) const { return mem.u32(state+field); }
    void write(Word field,Word value) const { mem.put32(state+field,value); }
    Address pc() const { return read(local::script); }
    Address stack(Word n) const { return frame.sp+n; }
    Address playerBody() const { return mem.u32(world::playerBody); }
    Word call(Address target,std::initializer_list<Word> args={}) const { return frame.call(target,args); }
    bool skipping() const { return read(local::phase)==Word(Phase::skip); }
    void advance(Word bytes) const;
    void wait(Phase phase);
    Address name(Address key) const;
    void execute();
    void command(Word op);
    void animation(bool loop);
    void applyPose();
    void walk();
    void fade();
    void zoom();
    void dialogue(bool listClues);
    void startPath();
    void samplePath();
    Word pathIndex(Address path,Word requested,bool last=false);
    void positionOnPath(Word offset,bool relative);
    void sharedItem(bool fromInventory);
    void shadow();
    void setActorPose(Address target,Address rotation,Address scale,Address position);
    void copyToPlayer();
    void copyToActors(bool usePoint);
    void song();
};
} // namespace recovered::player::cinema
