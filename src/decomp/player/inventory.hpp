#pragma once
#include "player.hpp"

namespace recovered::inventory {
using namespace player;

// Each name is a 16-byte record. The matching status byte retains its high
// nibble when an item enters or leaves the inventory.
enum class Status : Word { absent, held, spent };
constexpr Address selected     = revision(0x800C0B44,0x800C0BA4);
constexpr Address count        = revision(0x800B32B0,0x800B3310);
constexpr Address flags        = revision(0x800B58FC,0x800B595C);
constexpr Address names        = revision(0x800BFAC8,0x800BFB28);
constexpr Address savedIndex   = revision(0x800BB710,0x800BB770);
constexpr Address savedCount   = revision(0x800BB48C,0x800BB4EC);
constexpr Address savedFlags   = revision(0x800B581C,0x800B587C);
constexpr Address lastAdded    = revision(0x800B3234,0x800B3294);
constexpr Address lastSpent    = revision(0x800B790C,0x800B796C);

constexpr Address itemModels   = revision(0x800BB03C,0x800BB09C);
constexpr Address baseName     = revision(0x800934D0,0x80093530);
constexpr Address menuData     = revision(0x80094D64,0x80094DC4);
constexpr Address menuCount    = revision(0x80094D68,0x80094DC8);

constexpr Address copyBytes    = 0x80054B88;
constexpr Address allocate     = 0x80054D34;
constexpr Address release      = 0x80054D9C;
constexpr Address compareNames = revision(0x8007F920,0x8007F980);

inline void freePointer(const Frame& frame, Address slot) {
    if(const auto data = frame.mem.u32(slot)) {
        frame.call(release,{data});
        frame.mem.put32(slot,0);
    }
}
} // namespace recovered::inventory
