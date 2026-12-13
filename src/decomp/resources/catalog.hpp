#pragma once
#include "resource_calls.hpp"

namespace recovered::resources {

// The catalog is read into guest memory. Offsets, pointers and cache slots
// stay 32 bits wide even on a 64-bit host. Every offset below is in bytes.
enum class Bank : unsigned { models, commands, secondary };
constexpr std::array banks{ Bank::models, Bank::commands, Bank::secondary };

struct Record {
    Memory mem;
    Address at;
    static constexpr uint32_t stride = 16;
    Address name() const { return mem.u32(at); }
    uint32_t offset() const { return mem.u32(at+4); }
    struct Payload {
        uint32_t flags_size;
        bool compressed() const { return (flags_size & 0x80000000)!=0; }
        uint32_t size() const { return flags_size & 0x7fffffff; }
    };
    Payload payload() const { return {mem.u32(at+8)}; }
    Address cached() const { return mem.u32(at+12); }
    void cache(Address data) const { mem.put32(at+12,data); }
};

struct Table {
    Memory mem;
    Address at;
    static constexpr uint32_t stride = 8 + 256*4;
    Address records() const { return mem.u32(at); }
    uint32_t count() const { return mem.u32(at+4); }
    Address bucket(uint8_t hash) const { return at+8 + 4*hash; }
};

struct Catalog {
    Memory mem;
    Address at;
    Table table(Bank bank) const { return {mem,mem.u32(at+4+4*unsigned(bank))}; }
    uint32_t rom(Bank bank) const { return mem.u32(at + (bank==Bank::secondary ? 0x14 : 0x10)); }
    Address dependency(uint32_t offset) const { return mem.u32(at+0x18) + offset; }
};

namespace entry {
constexpr Address relocate_list = revision(0x8005FC94,0x8005FCE4);
constexpr Address relocate_models = revision(0x8005FDC8,0x8005FE18);
constexpr Address load_models = revision(0x8005FF48,0x8005FF98);
constexpr Address relocate_commands = revision(0x800600E4,0x80060134);
constexpr Address attach_child = revision(0x8005A894,0x8005A8E4);
constexpr Address attach_root = revision(0x8005A8DC,0x8005A92C);
constexpr Address detach = revision(0x8005A92C,0x8005A97C);
constexpr Address create_node = revision(0x8005AB08,0x8005AB58);
constexpr Address destroy_node = revision(0x8005ABE0,0x8005AC30);
} // namespace entry
} // namespace recovered::resources
