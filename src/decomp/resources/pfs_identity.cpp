#include "pfs.hpp"

namespace recovered {
using namespace pfs;

namespace {
constexpr auto checksum_id=revision(0x8007A734,0x8007A794);
constexpr auto probe=revision(0x8007A348,0x8007A3A8);
constexpr auto check_files=revision(0x8007DE00,0x8007DE60);
constexpr uint32_t bad_id=10;

void id_blocks(Memory m,Address blocks) {
    m.put16(blocks,1);
    m.put16(blocks+2,3);
    m.put16(blocks+4,4);
    m.put16(blocks+6,6);
}

// Initialization calls a standalone checksum function. Recovery computes
// the same two values inline and leaves both running sums in the frame.
bool id_matches(Session& f,Address id,Address scratch) {
    auto& m=f.mem;
    m.put16(scratch+2,0);
    m.put16(scratch,0);
    uint32_t sum=0,inverse=0;
    for (unsigned i=0;i<28;i+=2) {
        const uint32_t word=m.u16(id+i);
        sum=m.u16(scratch)+word;
        inverse=m.u16(scratch+2)+~word;
        m.put16(scratch,uint16_t(sum));
        m.put16(scratch+2,uint16_t(inverse));
    }
    f.cpu.r4=extend(inverse);
    f.cpu.r5=extend(id+28);
    f.cpu.r6=extend(sum);
    f.cpu.r7=extend(id+28);
    f.cpu.r3=m.u16(id+28);
    if (f.cpu.r3!=uint16_t(sum)) return false;
    f.cpu.r3=m.u16(id+30);
    return f.cpu.r3==uint16_t(inverse);
}

uint32_t read_label(Session& f,Address id) {
    // Each bank has a primary inode page and one mirrored page. The fixed
    // header, directory, and the inode copies precede all allocatable pages.
    f.call(copy_bytes,id,f.handle+12,32);
    const auto queue=f.queue();
    const auto channel=f.channel();
    f.mem.put32(f.handle+0x4c,f.mem.u8(id+27));
    const auto banks=f.mem.u8(id+26);
    f.mem.put32(f.handle+0x50,16);
    f.mem.put32(f.handle+0x54,8);
    f.mem.put8(f.handle+0x64,banks);
    const auto mirror=(1+f.mem.u8(f.handle+0x64))*8u;
    f.mem.put32(f.handle+0x60,3+2*banks);
    const auto distance=f.mem.u8(f.handle+0x64)*8u;
    f.cpu.r3=distance;
    f.mem.put32(f.handle+0x58,mirror);
    f.mem.put32(f.handle+0x5c,mirror+distance);
    return f.call(read_block,queue,channel,7,f.handle+0x2c);
}

uint32_t initialize(Session& f,Address queue,uint32_t channel) {
    auto& m=f.mem;
    f.call(serial_acquire);
    auto status=f.call(check_status,queue,channel);
    f.call(serial_release);
    if (status) return status;

    f.live(0,f.handle,queue,channel);
    m.put32(f.handle+4,queue);
    m.put32(f.handle+8,channel);
    m.put32(f.handle,0);
    if (f.call(probe,f.handle) || f.select(0)) return uint32_t(f.cpu.r2);
    Address id=f.sp+16;
    if (f.read(1,id)) return uint32_t(f.cpu.r2);
    f.call(checksum_id,id,f.sp+80,f.sp+82);
    f.cpu.r18=extend(id);
    f.cpu.r3=m.u16(id+28);
    bool valid=f.cpu.r3==m.u16(f.sp+80);
    if (valid) {
        f.cpu.r3=m.u16(id+30);
        valid=f.cpu.r3==m.u16(f.sp+82);
    }
    if (!valid) {
        status=f.call(validate_id,f.handle,id);
        if (status) {
            const auto flags=m.u32(f.handle)|4;
            f.cpu.r3=flags;
            m.put32(f.handle,flags);
            return status;
        }
    }
    if (!(m.u16(id+24)&1)) {
        f.cpu.r18=extend(f.sp+48);
        status=f.call(rebuild_id,f.handle,id,f.sp+48);
        if (status==bad_id) m.put32(f.handle,m.u32(f.handle)|4);
        if (status) return status;
        id=f.sp+48;
        if (!(m.u16(id+24)&1)) return wrong_device;
    }
    if (read_label(f,id)) return uint32_t(f.cpu.r2);
    status=f.call(check_files,f.handle);
    const auto flags=m.u32(f.handle)|1;
    f.cpu.r3=flags;
    m.put32(f.handle,flags);
    return status;
}

bool equal_blocks(Session& f,Address a,Address b) {
    for (unsigned i=0;i<32;++i) {
        f.cpu.r3=f.mem.u8(a+i);
        if (f.cpu.r3!=f.mem.u8(b+i)) return false;
    }
    return true;
}
} // namespace

void pfs_initialize(uint8_t* ram,recomp_context* ctx) {
    Session f{ram,ctx,__func__,112,88,4};
    const auto queue=f.handle;
    f.handle=uint32_t(ctx->r5);
    ctx->r2=extend(initialize(f,queue,uint32_t(ctx->r6)));
}

void pfs_restore_id(uint8_t* ram,recomp_context* ctx) {
    Session f{ram,ctx,__func__,72,40,6};
    const Address id=uint32_t(ctx->r5), blocks=f.sp+24;
    if (f.mem.u8(f.handle+0x65) && f.select(0)) return;
    id_blocks(f.mem,blocks);
    // The caller already rejected the primary ID. Use the first valid
    // backup and replace all other copies, including the primary.
    unsigned source=1;
    for (;source<4;++source) {
        if (f.read(f.mem.u16(blocks+2*source),id)) return;
        if (id_matches(f,id,f.sp+32)) break;
    }
    if (source==4) {ctx->r2=bad_id; return;}
    for (unsigned i=0;i<4;++i) {
        if (i!=source && f.write(f.mem.u16(blocks+2*i),id,1)) return;
    }
    ctx->r2=0;
}

void pfs_load_id(uint8_t* ram,recomp_context* ctx) {
    Session f{ram,ctx,__func__,104,88,2};
    Address id=f.sp+16;
    auto failed=[&](uint32_t error) {ctx->r3=extend(error); return error!=0;};
    if (f.mem.u8(f.handle+0x65) && failed(f.select(0))) return;
    if (failed(f.read(1,id))) return;
    if (!id_matches(f,id,f.sp+80)) {
        const auto error=f.call(validate_id,f.handle,id);
        ctx->r3=extend(error);
        if (error==bad_id) {
            if (failed(f.call(rebuild_id,f.handle,id,f.sp+48))) return;
            id=f.sp+48;
        } else if (error) return;
    }
    if (!(f.mem.u16(id+24)&1)) {
        if (failed(f.call(rebuild_id,f.handle,id,f.sp+48))) return;
        id=f.sp+48;
        if (!(f.mem.u16(id+24)&1)) {ctx->r2=wrong_device; return;}
    }
    ctx->r3=extend(read_label(f,id));
}

void pfs_rebuild_id(uint8_t* ram,recomp_context* ctx) {
    Session f{ram,ctx,__func__,128,96,7};
    auto& m=f.mem;
    const Address original=uint32_t(ctx->r5), id=uint32_t(ctx->r6);
    const Address pattern=f.sp+24, copy=f.sp+56, blocks=f.sp+88;
    m.put32(id,~0u);
    m.put32(id+4,f.call(revision(0x8007D860,0x8007D8C0)));
    for (unsigned i : {8u,16u}) {
        const auto high=m.u32(original+i);
        const auto low=m.u32(original+i+4);
        ctx->r3=extend(low);
        m.put32(id+i,high);
        m.put32(id+i+4,low);
    }
    if (m.u8(f.handle+0x65) && f.select(0)) return;

    // Probe writable banks and check that higher banks do not wrap to
    // bank zero. An alias changes the 0x80 marker in the first block.
    unsigned banks=0;
    for (;banks<62;++banks) {
        if (f.select(banks)) return;
        const auto error=f.read(0,pattern);
        ctx->r3=extend(pattern+1);
        if (error) return;
        m.put8(pattern,uint8_t(0x80|banks));
        for (unsigned i=1;i<32;++i) m.put8(pattern+i,uint8_t(~m.u8(pattern+i)));
        ctx->r3=extend(pattern+32);
        if (f.write(0,pattern) || f.read(0,copy)) return;
        if (!equal_blocks(f,copy,pattern)) break;
        if (banks) {
            if (f.select(0) || f.read(0,pattern)) return;
            ctx->r3=m.u8(pattern);
            if (ctx->r3!=0x80) break;
        }
    }
    if (m.u8(f.handle+0x65) && f.select(0)) return;
    const auto flags=m.u16(original+24);
    m.put8(id+26,uint8_t(banks));
    m.put16(id+24,uint16_t((flags&0xfffe) | (banks!=0)));
    const auto version=m.u8(original+27);
    m.put16(id+30,0);
    m.put16(id+28,0);
    m.put8(id+27,version);
    for (unsigned i=0;i<28;i+=2) {
        const uint32_t word=m.u16(id+i);
        m.put16(id+28,uint16_t(m.u16(id+28)+word));
        ctx->r3=extend(~word);
        m.put16(id+30,uint16_t(m.u16(id+30)+~word));
    }
    id_blocks(m,blocks);
    for (unsigned i=0;i<4;++i) {
        if (f.write(m.u16(blocks+2*i),id,1)) return;
    }
    if (f.read(1,pattern)) return;
    ctx->r2=equal_blocks(f,pattern,id) ? 0 : wrong_device;
}
} // namespace recovered
