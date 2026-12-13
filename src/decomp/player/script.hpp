#pragma once
#include "scene.hpp"

namespace recovered::player::script {
using scene::data;
using scene::engine;
constexpr Address randomIndex=engine(0x80068CD4);
constexpr Address namedActor=0x8003F4A4, namedPoint=engine(0x800669CC);
constexpr Address copyString=revision(0x8007FA30,0x8007FA90);
constexpr Address compareString=revision(0x8007F920,0x8007F980);
constexpr Address variables=data(0x80094874), flags=data(0x8009488C), episodeFlags=data(0x80094880);
constexpr Address previousRoom=data(0x800BB250), selectedItem=data(0x800C0B44);
constexpr Address inventory=data(0x800B58FC), inventorySize=data(0x800B32B0);
constexpr Address activeSong=data(0x800BFB20), songHandle=data(0x800B3220), songNumber=data(0x800BBAB0);
constexpr Address fadeTicks=data(0x800B2DE4), fadeAlpha=data(0x800BFB08);
constexpr Address pathTable=data(0x800C065C);

namespace local {
constexpr Word bits=4, resume=0x0C, variables=0x10, sound=0x20, floor=0x24;
constexpr Word resumePending=0x60, completed=0x6C, loop=0x70, floorId=0xAC;
constexpr Word mode=0xD8, step=0xE4, frame=0xE8, path=0xEC, clip=0x11C, joints=0x128;
}

// Scripts consist of word-aligned records. Short branches store their target
// as a count of words from the current record. Names occupy 16 bytes each.
struct Machine {
    const Frame& frame;
    Memory mem;
    recomp_context& cpu;
    Address pc;
    const Address body, state, trigger, result, stopped;
    const bool attached;
    Machine(const Frame& owner)
        : frame(owner),mem(owner.mem),cpu(owner.cpu),pc(Word(cpu.r4)),
          body(Word(cpu.r5)),state(Word(cpu.r6)),trigger(frame.sp+0x41C),
          result(frame.sp+0x424),stopped(frame.sp+0x42C),attached(body && state) {}

    Word u8(Word n) const { return mem.u8(pc+n); }
    Word s8(Word n) const { return Word(mem.s8(pc+n)); }
    Word u16(Word n) const { return mem.u16(pc+n); }
    Word s16(Word n) const { return Word(mem.s16(pc+n)); }
    Word u32(Word n) const { return mem.u32(pc+n); }
    Address playerBody() const { return mem.u32(world::playerBody); }
    Address stack(Word offset) const { return frame.sp+offset; }
    Word call(Address target,std::initializer_list<Word> arguments={}) const {
        return frame.call(target,arguments);
    }
    void stop() const { mem.put32(stopped,1); }
    void pauseAt(Word next) const;
    void execute();
    Word branch(Word op);
    bool test(Word op);
    bool facing(bool fromPlayer);
    void writeVariable(Word op);
    void playClip();
    void poseClip();
    void wakeActor(Address actor);
    void refreshActor(Address actor);
    void placeByPoint(bool named);
    void placeByPath(bool named);
    void advancePath();
    Word pathIndex(Address path,Word requested,bool resume);
    void stopSong();
    void fade();
    void spawnActor();
    void pathForPlayer();
    void loadModel(bool replacing);
    void showDialogue();
    void approach();
    void offsetFromPlayer();
    void setMeter();
    void groupById(Word op);
    void playSong(bool ambient);
    void sceneAction(Word op);
    void actorAction(Word op);
    void extendedAction(Word op);
};
} // namespace recovered::player::script
