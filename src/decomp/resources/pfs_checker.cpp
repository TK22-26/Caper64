#include "pfs.hpp"

namespace recovered {
using namespace pfs;
namespace {
constexpr uint32_t bad_checksum=3;
constexpr Address index_links=revision(0x8007E260,0x8007E2C0);
constexpr Address count_links=revision(0x8007E3B8,0x8007E418);

// Recoverable checksum errors are accepted here because the checker
// reconstructs both inode copies after it has validated the directory.
bool fatal_error(Session& f,uint32_t result) {
    f.cpu.r3=result!=0 && result!=bad_checksum;
    return f.cpu.r3!=0;
}

struct Check : Session {
    Address rebuilt, table, entry, heads, index;
    unsigned cached=0xfe, cleared=0;

    Check(uint8_t* ram,recomp_context* ctx,const char* name)
        : Session(ram,ctx,name,0x4a0,0x478,9), rebuilt(sp+0x18), table(sp+0x118),
          entry(sp+0x218), heads(sp+0x238), index(sp+0x258) {}

    int capacity() const { return mem.s32(handle+0x50); }
    unsigned banks() const { return mem.u8(handle+0x64); }
    uint16_t block(unsigned file) const { return uint16_t(mem.u32(handle+0x5c)+file); }
    uint32_t inode(Address data,bool store,unsigned bank) {
        return call(access_inode,handle,data,store,bank);
    }

    uint32_t clear_entry(int file) {
        call(revision(0x800763A0,0x800763F0),entry,32);
        if (mem.u8(handle+0x65) && select(0)) return uint32_t(cpu.r2);
        cpu.r30=++cleared;
        return write(block(file),entry);
    }

    uint32_t check_chain(int file) {
        cpu.r16=0;
        cpu.r18=file;
        cpu.r23=extend(rebuilt);
        if (read(block(file),entry)) return uint32_t(cpu.r2);
        const auto publisher=mem.u16(entry+4);
        const auto game=mem.u32(entry);
        if (!publisher && !game) return 0;
        if (!publisher || !game) return clear_entry(file);

        // The head has no predecessors. Each subsequent page must have
        // exactly one, or two files would share the same storage.
        auto link=mem.u16(entry+6);
        unsigned expected=0, bank=0xff;
        while (link>=mem.s32(handle+0x60)) {
            const auto next=unsigned(link>>8);
            cpu.r3=banks();
            if (next>=cpu.r3) break;
            const auto page=link&0xff;
            cpu.r3=next;
            if (!page || page>=128) break;
            cpu.r7=next;
            cpu.r19=next;
            cpu.r20=link;
            cpu.r21=expected;
            if (next!=bank) {
                bank=next;
                uint32_t error=0;
                if (bank!=cached) {
                    error=inode(table,false,bank);
                    cached=bank;
                    cpu.r16=extend(error);
                    cpu.r22=bank;
                }
                if (fatal_error(*this,error)) return error;
            }
            const auto references=call(count_links,handle,uint32_t(link)<<16,index);
            if (references!=expected) return clear_entry(file);
            link=mem.u16(table+2*page);
            expected=1;
        }
        return link==1 ? 0 : clear_entry(file);
    }

    uint32_t collect_heads() {
        for (int file=0;file<capacity();++file) {
            if (read(block(file),entry)) return uint32_t(cpu.r2);
            uint16_t head=0;
            if (mem.u16(entry+4) && mem.u32(entry)) {
                const auto link=mem.u16(entry+6);
                cpu.r3=link;
                if (link>=mem.u16(handle+0x62)) head=link;
            }
            mem.put16(heads+2*file,head);
        }
        return 0;
    }

    uint32_t rebuild_bank(unsigned bank) {
        live(0,handle,bank,bank,rebuilt,heads,table);
        const auto error=inode(table,false,bank);
        if (fatal_error(*this,error)) return error;
        const auto reserved=bank ? 1 : mem.s32(handle+0x60);
        int page=0;
        for (;page<reserved;++page) mem.put16(rebuilt+page*2,mem.u16(table+page*2));
        for (;page<128;++page) mem.put16(rebuilt+page*2,3);
        cpu.r3=extend((reserved<128 ? rebuilt : table)+2u*page);

        // Retain only pages reachable from a surviving file. Each head is
        // advanced as its chain crosses a bank boundary.
        unsigned count=0;
        for (int file=0;file<capacity();++file) {
            ++count;
            const Address cursor=heads+file*2;
            while (mem.u8(cursor)==bank) {
                const auto link=mem.u16(cursor);
                if (link<mem.u16(handle+0x62)) {
                    cpu.r3=1;
                    break;
                }
                const auto offset=2u*mem.u8(cursor+1);
                const auto next=mem.u16(table+offset);
                cpu.r3=next;
                mem.put16(rebuilt+offset,next);
                mem.put16(cursor,next);
            }
        }
        cpu.r16=extend(error);
        cpu.r18=count;
        return inode(rebuilt,true,bank);
    }

    uint32_t run() {
        cpu.r17=extend(handle);
        cpu.r22=cached;
        cpu.r30=0;
        auto error=call(check_id,handle);
        if (error==swap_error) error=call(revision(0x8007ABC8,0x8007AC28),handle);
        if (error) return error;
        cpu.r16=0;
        if (call(index_links,handle,index)) return uint32_t(cpu.r2);
        for (int file=0;file<capacity();++file) {
            if (const auto result=check_chain(file)) return result;
        }
        if (const auto result=collect_heads()) return result;
        for (unsigned bank=0;bank<banks();++bank) {
            if (const auto result=rebuild_bank(bank)) return result;
            cpu.r4=extend(handle);
        }
        cpu.r3=extend(~2u);
        const auto flags=mem.u32(handle);
        mem.put32(handle,cleared ? flags|2 : flags&~2u);
        return 0;
    }
};
} // namespace

void pfs_check_files(uint8_t* ram,recomp_context* ctx) {
    Check f{ram,ctx,__func__};
    ctx->r2=extend(f.run());
}

// Index incoming cross-bank links by destination bank and groups of four
// pages. This lets the reference counter skip banks with no possible match.
void pfs_index_links(uint8_t* ram,recomp_context* ctx) {
    Session f{ram,ctx,__func__,0x130,0x110,7};
    const Address index=uint32_t(ctx->r5), table=f.sp+16;
    for (unsigned i=256;i>0;--i) f.mem.put8(index+256+i,0);
    f.mem.put8(index+256,0xff);
    auto banks=f.mem.u8(f.handle+0x64);
    for (unsigned bank=0;bank<banks;++bank) {
        const auto first=bank ? 1 : f.mem.s32(f.handle+0x60);
        f.live(bank,first,f.handle,bank,index,table,1);
        if (fatal_error(f,f.call(access_inode,f.handle,table,0,bank))) return;
        for (int i=first;i<128;++i) {
            const auto link=f.mem.u16(table+2*i);
            if (link<f.mem.s32(f.handle+0x60) || (link>>8)==bank) continue;
            const auto group=((link>>8)&7)*32+((link&127)>>2);
            const auto bits=f.mem.u8(index+257+group);
            f.mem.put8(index+257+group,uint8_t(bits|(1u<<(bank&7))));
        }
        banks=f.mem.u8(f.handle+0x64);
        ctx->r3=banks;
    }
    ctx->r2=0;
}

void pfs_count_links(uint8_t* ram,recomp_context* ctx) {
    Session f{ram,ctx,__func__,64,24,8};
    const auto link=uint16_t(ctx->r5>>16);
    const auto target=unsigned(link>>8);
    const Address index=uint32_t(ctx->r6);
    const auto group=((link&255)>>2)+(target&7)*32;
    ctx->r3=(link&255)>>2;
    ctx->r6=target;
    unsigned count=0;
    auto banks=f.mem.u8(f.handle+0x64);
    for (unsigned bank=0;bank<banks;++bank) {
        const auto first=bank ? 1 : f.mem.s32(f.handle+0x60);
        ctx->r7=bank;
        if (bank==target || (f.mem.u8(index+257+group)&(1u<<(bank&7)))) {
            if (bank!=f.mem.u8(index+256)) {
                f.live(count,index,bank,first,f.handle,link,target,group);
                if (fatal_error(f,f.call(access_inode,f.handle,index,0,bank))) return;
                f.mem.put8(index+256,uint8_t(bank));
            }
            int i=first;
            for (;i<128 && count<2;++i) count+=f.mem.u16(index+2*i)==link;
            if (count>=2) {
                ctx->r3=i<128;
                ctx->r2=2;
                return;
            }
        }
        banks=f.mem.u8(f.handle+0x64);
        ctx->r3=banks;
    }
    if (banks) ctx->r7=banks;
    ctx->r2=count;
}

void pfs_detect_devices(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,96,56,8};
    const Address queue=uint32_t(ctx->r4), out=uint32_t(ctx->r5), samples=f.sp+16;
    constexpr auto count=revision(0x800BAFB8,0x800BB018);
    f.call(serial_acquire);
    unsigned channels=0;
    uint32_t result=0;
    for (int attempts=3;attempts>0;--attempts) {
        f.call(revision(0x8007E69C,0x8007E6FC),0);
        f.call(serial_start,1,packets);
        f.call(receive,queue,f.sp+32,1);
        result=f.call(serial_start,0,packets);
        f.call(receive,queue,f.sp+32,1);
        f.call(revision(0x8007E740,0x8007E7A0),f.sp+36,samples);
        const auto ports=f.mem.u8(count);
        unsigned i=0;
        while (i<ports && (f.mem.u8(samples+i*4+2)&4)) ++i;
        channels=f.mem.u8(count);
        ctx->r3=channels;
        if (ports) ctx->r5=ports;
        if (i==channels) break;
    }
    unsigned mask=0;
    for (unsigned i=0;i<channels;++i) {
        const Address sample=samples+i*4;
        if (!f.mem.u8(sample+3) && (f.mem.u8(sample+2)&1)) mask|=1u<<(i&31);
    }
    ctx->r4=channels;
    if (channels) {
        ctx->r5=channels;
        ctx->r6=1;
        ctx->r3=extend(samples+channels*4);
    }
    f.mem.put8(out,uint8_t(mask));
    f.call(serial_release);
    ctx->r2=extend(result);
}
} // namespace recovered
