#pragma once
#include "io.hpp"

namespace recovered::pfs {
using namespace io;

// Controller Pak protocol, shared between the PIF transport and the
// directory/inode layer. Distinct handles can use the same SI queue.
constexpr Address serial_start = revision(0x800776A0,0x800776F0);
constexpr Address serial_acquire = revision(0x800777A4,0x800777F4);
constexpr Address serial_release = revision(0x80077810,0x80077860);
constexpr Address check_status = revision(0x8007A480,0x8007A4E0);
constexpr Address choose_bank = revision(0x8007A690,0x8007A6F0);
constexpr Address read_block = revision(0x8007B190,0x8007B1F0);
constexpr Address write_block = revision(0x8007B380,0x8007B3E0);
constexpr Address compare_bytes = revision(0x8007C930,0x8007C990);
constexpr Address copy_bytes = revision(0x8007CA40,0x8007CAA0);
constexpr Address address_crc = revision(0x8007DA60,0x8007DAC0);
constexpr Address data_crc = revision(0x8007DACC,0x8007DB2C);
constexpr Address check_id = revision(0x8007AD94,0x8007ADF4);
constexpr Address access_inode = revision(0x8007AE4C,0x8007AEAC);
constexpr Address search_file = revision(0x80079D80,0x80079DE0);
constexpr Address validate_id = revision(0x8007AA64,0x8007AAC4);
constexpr Address rebuild_id = revision(0x8007A778,0x8007A7D8);
constexpr Address packets = revision(0x800C0D30,0x800C0D90);
constexpr Address motor_packets = revision(0x800B2CE0,0x800B2D40);
constexpr Address last_command = revision(0x800BB9B4,0x800BBA14);
constexpr Address cached_bank = revision(0x80091B44,0x80091BA4);

constexpr unsigned block_size=32;
constexpr unsigned bank_control=0x400;
constexpr uint32_t swap_error=2, transfer_error=4, uninitialized=5, wrong_device=11;

struct Session : Frame {
    Address handle;
    Session(uint8_t* ram, recomp_context* ctx, const char* name, uint32_t bytes, uint32_t base, uint32_t count)
        : Frame(ram,ctx,name,bytes,base,count), handle(uint32_t(ctx->r4)) {}

    Address queue() const { return mem.u32(handle+4); }
    uint32_t channel() const { return mem.u32(handle+8); }
    uint32_t select(uint32_t bank) { return call(choose_bank,handle,bank); }
    uint32_t read(uint32_t block, Address buffer) {
        const auto q=queue();
        return call(read_block,q,channel(),block,buffer);
    }
    uint32_t write(uint32_t block, Address buffer, uint32_t force=0) {
        mem.put32(sp+16,force);
        const auto q=queue();
        return call(write_block,q,channel(),block,buffer);
    }
    uint32_t status() {
        const auto q=queue();
        return call(check_status,q,channel());
    }
};

inline gpr read_packet_word(Memory m, Address at) {
    return do_lwr(m.ram,do_lwl(m.ram,0,0,extend(at)),3,extend(at));
}
inline void write_packet_word(Memory m, Address at, gpr word) {
    do_swl(m.ram,0,extend(at),word);
    do_swr(m.ram,3,extend(at),word);
}
} // namespace recovered::pfs
