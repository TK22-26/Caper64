#include "pfs.hpp"

namespace recovered {
using namespace pfs;
namespace {
// A directory entry is one 32-byte block. A page is 8 blocks; each inode
// table maps 128 pages in one bank. A link stores bank in the high byte
// and page in the low byte. Page zero carries the inode table checksum.
constexpr unsigned end_page=1, free_page=3;
constexpr unsigned corrupt=3, invalid_file=5, unreadable=6;
constexpr Address free_space=revision(0x80079F40,0x80079FA0);
constexpr Address reserve_pages=revision(0x8007945C,0x800794BC);
constexpr Address free_pages=revision(0x8007972C,0x8007978C);

struct Directory : Session {
    using Session::Session;
    bool mounted() const { return mem.u32(handle)&1; }
    int32_t capacity() const { return mem.s32(handle+0x50); }
    uint16_t block(uint32_t file) const { return uint16_t(mem.u32(handle+0x5c)+file); }
    uint8_t banks() const { return mem.u8(handle+0x64); }
    uint8_t bank() const { return mem.u8(handle+0x65); }
    uint32_t inode(uint32_t bank,Address table,bool store=false) {
        return call(access_inode,handle,table,store,bank);
    }
    bool entry_valid(Address entry) const {
        return mem.u16(entry+4) && mem.u32(entry);
    }
};

bool matches(Directory& f,Address field,Address key,unsigned size) {
    for (unsigned i=0;i<size;++i) {
        const auto byte=f.mem.u8(field+i);
        f.cpu.r3=byte;
        if (byte!=f.mem.u8(key+i)) return false;
    }
    return true;
}
} // namespace

void pfs_file_count(uint8_t* ram,recomp_context* ctx) {
    Directory f{ram,ctx,__func__,80,56,5};
    const Address total=uint32_t(ctx->r5), used=uint32_t(ctx->r6), entry=f.sp+16;
    if (!f.mounted()) {ctx->r2=uninitialized; return;}
    if (f.call(check_id,f.handle)) return;
    if (f.bank() && f.select(0)) return;
    uint32_t n=0;
    for (int i=0;i<f.capacity();++i) {
        if (f.read(f.block(i),entry)) return;
        if (f.entry_valid(entry)) ++n;
    }
    f.mem.put32(used,n);
    f.mem.put32(total,f.capacity());
    f.status();
}

void pfs_free_bytes(uint8_t* ram,recomp_context* ctx) {
    Directory f{ram,ctx,__func__,0x130,0x110,6};
    const Address result=uint32_t(ctx->r5), table=f.sp+16;
    ctx->r18=extend(f.handle);
    ctx->r19=0;
    ctx->r21=extend(result);
    if (!f.mounted()) {ctx->r2=uninitialized; return;}
    if (f.call(check_id,f.handle)) return;
    uint32_t count=0;
    auto banks=f.banks();
    for (unsigned bank=0;bank<banks;++bank) {
        f.live(bank,bank,f.handle,count,table,result);
        if (f.inode(bank,table)) return;
        const auto first=bank ? 1 : f.mem.s32(f.handle+0x60);
        for (int page=first;page<128;++page) count+=f.mem.u16(table+2u*page)==free_page;
        ctx->r4=extend(first<128 ? 128 : first);
        banks=f.banks();
        ctx->r3=banks;
    }
    f.mem.put32(result,count*256);
    ctx->r2=0;
}

void pfs_find_file(uint8_t* ram,recomp_context* ctx) {
    Directory f{ram,ctx,__func__,96,56,9};
    const auto company=uint16_t(ctx->r5);
    const auto game=uint32_t(ctx->r6);
    const Address name=uint32_t(ctx->r7), extension=f.mem.u32(f.sp+112);
    const Address file=f.mem.u32(f.sp+116), entry=f.sp+16;
    if (!f.mounted()) {ctx->r2=uninitialized; return;}
    if (f.call(check_id,f.handle)) return;
    for (int i=0;i<f.capacity();++i) {
        if (f.read(f.block(i),entry)) return;
        ctx->r7=0;
        if (f.status()) return;
        const auto id=f.mem.u16(entry+4);
        ctx->r3=id;
        if (id!=company || f.mem.u32(entry)!=game) continue;
        const bool same_name=!name || matches(f,entry+16,name,16);
        ctx->r3=same_name;
        if (!same_name || (extension && !matches(f,entry+12,extension,4))) continue;
        f.mem.put32(file,i);
        ctx->r2=0;
        return;
    }
    f.mem.put32(file,~0u);
    ctx->r2=invalid_file;
}

void pfs_file_info(uint8_t* ram,recomp_context* ctx) {
    Directory f{ram,ctx,__func__,0x150,0x130,6};
    const auto file=int32_t(ctx->r5);
    const Address out=uint32_t(ctx->r6), table=f.sp+16, entry=f.sp+0x110;
    ctx->r3=file<0;
    if (file>=f.capacity() || file<0 || !f.mounted()) {ctx->r2=invalid_file; return;}
    if (f.call(check_id,f.handle)) return;
    if (f.bank() && f.select(0)) return;
    if (f.read(f.block(file),entry)) return;
    if (!f.entry_valid(entry)) {ctx->r2=invalid_file; return;}

    uint16_t page=f.mem.u16(entry+6);
    uint32_t bytes=0;
    unsigned cached=0xff;
    for (;;) {
        ctx->r3=page;
        if (page<f.mem.s32(f.handle+0x60)) break;
        const unsigned bank=page>>8;
        ctx->r7=bank;
        if (bank!=cached) {
            f.live(page,f.handle,bank,bytes/256,out,table);
            if (f.inode(bank,table)) return;
            cached=bank;
        }
        page=f.mem.u16(table+2*(page&0xff));
        bytes+=256;
    }
    if (page!=end_page) {ctx->r2=corrupt; return;}
    f.mem.put32(out,bytes);
    f.mem.put16(out+8,f.mem.u16(entry+4));
    f.mem.put32(out+4,f.mem.u32(entry));
    f.call(copy_bytes,entry+16,out+14,16);
    f.call(copy_bytes,entry+12,out+10,4);
    f.status();
}

void pfs_release_pages(uint8_t* ram,recomp_context* ctx) {
    Memory m{ram,__func__};
    const Address handle=uint32_t(ctx->r4), inode=uint32_t(ctx->r5);
    const Address next=m.u32(uint32_t(ctx->r29)+16);
    const auto bank=uint8_t(ctx->r7);
    uint16_t page=uint8_t(ctx->r6);
    do {
        const auto link=inode+2*(page&0xff);
        page=m.u16(link);
        m.put16(link,free_page);
    } while (page>=m.s32(handle+0x60) && (page>>8)==bank);
    m.put16(next,page);
    ctx->r3=page;
    ctx->r2=0;
}

void pfs_allocate_pages(uint8_t* ram,recomp_context* ctx) {
    Memory m{ram,__func__};
    const Address handle=uint32_t(ctx->r4), table=uint32_t(ctx->r5);
    const int requested=int32_t(ctx->r6);
    const Address first=uint32_t(ctx->r7), sp=uint32_t(ctx->r29);
    const Address count=m.u32(sp+20);
    const auto bank=m.u8(sp+19);
    const Address tail=m.u32(sp+24);
    int page=bank ? 1 : m.s32(handle+0x60);
    while (page<128 && m.u16(table+2u*page)!=free_page) ++page;
    ctx->r2=0;
    ctx->r3=1;
    if (page==128) {
        m.put32(first,~0u);
        return;
    }
    m.put32(count,1);
    const auto head=page;
    auto last=page++;
    // If this bank runs out, leave the tail open so the caller can
    // splice in another bank's head before writing the inode back.
    bool need_more=1<requested && page<128;
    while (need_more) {
        if (m.u16(table+2u*page)==free_page) {
            m.put8(table+2u*last,bank);
            m.put8(table+2u*last+1,uint8_t(page));
            last=page;
            m.put32(count,m.u32(count)+1);
        }
        ++page;
        need_more=m.s32(count)<requested && page<128;
    }
    m.put32(first,head);
    if (page==128 && m.s32(count)<requested) {
        ctx->r3=0;
        m.put32(tail,last);
    } else {
        m.put16(table+2u*last,end_page);
        m.put32(tail,0);
    }
}

void pfs_delete_file(uint8_t* ram,recomp_context* ctx) {
    Directory f{ram,ctx,__func__,0x160,0x140,6};
    const Address table=f.sp+24, entry=f.sp+0x118, file=f.sp+0x138, next=f.sp+0x13c;
    const auto suffix=f.mem.u32(f.sp+0x170);
    const auto company=uint16_t(ctx->r5);
    ctx->r3=!ctx->r6;
    if (!company || !ctx->r6) {ctx->r2=invalid_file; return;}
    ctx->r17=extend(f.handle);
    f.mem.put32(f.sp+16,suffix);
    f.mem.put32(f.sp+20,file);
    if (f.call(search_file,f.handle,company)) return;
    if (f.bank() && f.select(0)) return;
    if (f.read(f.block(f.mem.u32(file)),entry)) return;

    auto bank=f.mem.u8(entry+6);
    auto banks=f.banks();
    auto page=f.mem.u8(entry+7);
    if (bank>=banks) {ctx->r2=corrupt; return;}
    do {
        f.live(bank,f.handle,page,bank,next,1);
        if (f.inode(bank,table)) return;
        f.mem.put32(f.sp+16,next);
        if (f.call(free_pages,f.handle,table,page,bank)) return;
        if (f.inode(bank,table,true)) return;
        if (f.mem.u16(next)==end_page) break;
        bank=f.mem.u8(next);
        banks=f.banks();
        page=f.mem.u8(next+1);
    } while (bank<banks);
    if (bank>=f.banks()) {ctx->r2=corrupt; return;}
    f.call(revision(0x800763A0,0x800763F0),entry,32);
    f.write(f.block(f.mem.u32(file)),entry);
}

namespace {
uint32_t create_file(Directory& f) {
    const Address table=f.sp+0x20, previous=f.sp+0x120;
    const Address entry=f.sp+0x220, space=f.sp+0x240;
    const Address head=f.sp+0x244, count=f.sp+0x248, tail=f.sp+0x24c;
    const Address suffix_arg=f.sp+0x2a8, result_arg=f.sp+0x2b0;
    const auto size=f.mem.s32(f.sp+0x2ac);
    f.mem.put16(f.sp+0x256,uint16_t(f.cpu.r5));
    const auto company=f.mem.u16(f.sp+0x256);
    f.mem.put32(f.sp+0x25c,uint32_t(f.cpu.r6));
    f.cpu.r3=!f.cpu.r6;
    f.mem.put32(f.sp+0x264,uint32_t(f.cpu.r7));
    if (!company || !f.cpu.r6) return invalid_file;
    int32_t pages=int32_t(uint32_t(size)+255)/256;
    f.cpu.r16=extend(size);
    f.cpu.r18=extend(f.handle);
    f.cpu.r19=extend(pages);
    f.cpu.r21=f.cpu.r22=f.cpu.r23=0;

    // Search once for a duplicate and once for an unused directory slot.
    const auto suffix=f.mem.u32(suffix_arg);
    const auto game=f.mem.u32(f.sp+0x25c);
    const auto name=f.mem.u32(f.sp+0x264);
    f.mem.put32(f.sp+16,suffix);
    f.mem.put32(f.sp+20,f.mem.u32(result_arg));
    auto status=f.call(search_file,f.handle,company,game,name);
    f.cpu.r3=extend(status);
    if (status && status!=invalid_file) return status;
    f.cpu.r3=extend(f.mem.u32(f.mem.u32(result_arg)));
    if (f.cpu.r3!=extend(-1)) return 9;
    f.call(free_space,f.handle,space);
    if (f.mem.s32(space)<size) return 7;
    if (!pages) return invalid_file;

    const auto result=f.mem.u32(result_arg);
    f.mem.put32(f.sp+16,0);
    f.mem.put32(f.sp+20,result);
    status=f.call(search_file,f.handle,0,0,0);
    f.cpu.r3=extend(status);
    if (status && status!=invalid_file) return status;
    f.cpu.r3=extend(f.mem.u32(f.mem.u32(result_arg)));
    if (f.cpu.r3==extend(-1)) return 8;

    auto banks=f.banks();
    uint32_t last=0;
    int last_bank=-1;
    uint16_t first=uint16_t(f.cpu.r30);
    for (unsigned bank=0;bank<banks;++bank) {
        f.live(bank,bank,f.handle,pages,previous);
        status=f.inode(bank,table);
        f.cpu.r3=extend(status);
        if (status) return status;
        f.mem.put32(f.sp+20,count);
        f.mem.put32(f.sp+16,bank);
        f.mem.put32(f.sp+24,tail);
        status=f.call(reserve_pages,f.handle,table,pages,head);
        f.cpu.r3=extend(status);
        if (status) return status;
        const auto start=f.mem.s32(head);
        if (start!=-1) {
            if (last_bank>=0) {
                f.mem.put8(previous+2*last,uint8_t(bank));
                f.mem.put8(previous+2*last+1,uint8_t(f.mem.u32(head)));
                status=f.inode(last_bank,previous,true);
                f.cpu.r3=extend(status);
                if (status) return status;
            } else {
                first=uint16_t((bank<<8)|uint8_t(start));
                f.cpu.r30=first;
            }
            if (f.mem.s32(count)>=pages) {
                pages=0;
                f.cpu.r19=0;
                status=f.inode(bank,table,true);
                f.cpu.r3=extend(status);
                if (status) return status;
                break;
            }
            f.call(copy_bytes,table,previous,256);
            last=f.mem.u32(tail);
            last_bank=bank;
            ++f.cpu.r21;
            f.cpu.r22=extend(last);
            f.cpu.r23=bank;
            pages=int32_t(uint32_t(pages)-f.mem.u32(count));
        }
        banks=f.banks();
        f.cpu.r3=banks;
    }
    if (pages>0) return corrupt;
    f.cpu.r3=extend(f.mem.u32(head));
    if (f.cpu.r3==extend(-1)) return corrupt;

    const auto publisher=f.mem.u16(f.sp+0x256);
    const auto label=f.mem.u32(f.sp+0x264);
    f.mem.put16(entry+4,publisher);
    const auto code=f.mem.u32(f.sp+0x25c);
    f.mem.put16(entry+6,first);
    f.mem.put16(entry+10,0);
    f.mem.put32(entry,code);
    f.call(copy_bytes,label,entry+16,16);
    f.call(copy_bytes,f.mem.u32(suffix_arg),entry+12,4);
    const auto index=f.mem.u32(result_arg);
    return f.write(f.block(f.mem.u32(index)),entry);
}

// The on-stack cursor is part of the guest ABI. Keep its cached bank and
// page in memory so other guest calls observe the same traversal.
struct FileCursor {
    Directory& f;
    Address table, cached, page;

    explicit FileCursor(Directory& file)
        : f(file), table(f.sp+0x38), cached(f.sp+0x138), page(f.sp+0x13a) {}

    uint32_t check_page(Address at, uint16_t link) {
        if (link>=f.mem.s32(f.handle+0x60)) {
            const auto bank=f.mem.u8(at);
            if (bank<f.banks()) {
                const auto offset=f.mem.u8(at+1);
                if (offset && offset<128) return 0;
            }
        }
        return f.mem.u16(at)==end_page ? invalid_file : corrupt;
    }

    uint32_t advance() {
        const auto bank=f.mem.u8(page);
        f.cpu.r7=bank;
        if (bank!=f.mem.u8(cached)) {
            f.mem.put8(cached,bank);
            const auto error=f.inode(bank,table);
            if (error) return error;
        }
        const auto offset=f.mem.u8(page+1);
        const auto link=f.mem.u16(table+2*offset);
        f.mem.put16(page,link);
        return check_page(page,link);
    }
};

uint32_t access_file(Directory& f) {
    const auto size=f.mem.s32(f.sp+0x170);
    const auto file=int32_t(f.cpu.r5), offset=int32_t(f.cpu.r7);
    const auto direction=uint32_t(f.cpu.r6);
    const auto mode=uint8_t(direction);
    const Address entry=f.sp+24;
    f.cpu.r3=file<0;
    if (file>=f.capacity() || file<0 || size<=0 || (size&31) || offset<0 ||
        (offset&31) || !f.mounted()) return invalid_file;
    f.cpu.r3=swap_error;
    if (f.call(check_id,f.handle)==swap_error) return swap_error;
    auto report=[&](uint32_t result) {
        f.cpu.r3=extend(result);
        return result;
    };
    if (f.bank() && report(f.select(0))) return uint32_t(f.cpu.r3);
    if (report(f.read(f.block(file),entry))) return uint32_t(f.cpu.r3);
    if (!f.entry_valid(entry)) return invalid_file;

    FileCursor cursor{f};
    const auto error=cursor.check_page(entry+6,f.mem.u16(entry+6));
    if (error) {f.cpu.r3=1; return error;}
    if (!mode && !(f.mem.u8(entry+8)&2)) return unreadable;
    f.mem.put8(cursor.cached,0xff);
    f.mem.put16(cursor.page,f.mem.u16(entry+6));

    int block=offset/32;
    for (;block>=8;block-=8) {
        f.live(f.handle,block,cursor.table,1,direction,file,size);
        if (report(cursor.advance())) return uint32_t(f.cpu.r3);
    }
    Address buffer=f.mem.u32(f.sp+0x174);
    for (int remaining=size/32;remaining>0;--remaining,++block,buffer+=32) {
        f.live(f.handle,block==8 ? cursor.table : block,buffer,remaining,direction,file,1);
        if (block==8) {
            if (report(cursor.advance())) return uint32_t(f.cpu.r3);
            block=0;
            f.cpu.r17=0;
        }
        const auto current=f.bank();
        const auto requested=f.mem.u8(cursor.page);
        if (current!=requested && report(f.select(requested))) return uint32_t(f.cpu.r3);
        const auto address=8*f.mem.u8(cursor.page+1)+block;
        const auto status=mode ? f.write(address,buffer) : f.read(address,buffer);
        if (report(status)) return status;
    }

    f.live(f.handle,block,buffer,0,direction,file,1);
    // The first successful write makes a new file readable.
    f.cpu.r3=mode;
    if (mode==1) {
        const auto flags=f.mem.u8(entry+8);
        f.cpu.r3=flags;
        if (!(flags&2)) {
            f.mem.put8(entry+8,flags|2);
            if (f.bank() && report(f.select(0))) return uint32_t(f.cpu.r3);
            if (report(f.write(f.block(file),entry))) return uint32_t(f.cpu.r3);
        }
    }
    return f.status();
}
} // namespace

void pfs_allocate_file(uint8_t* ram,recomp_context* ctx) {
    Directory f{ram,ctx,__func__,0x298,0x270,9};
    ctx->r2=extend(create_file(f));
}

void pfs_access_file(uint8_t* ram,recomp_context* ctx) {
    Directory f{ram,ctx,__func__,0x160,0x140,7};
    ctx->r2=extend(access_file(f));
}
} // namespace recovered
