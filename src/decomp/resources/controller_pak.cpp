#include "io.hpp"

namespace recovered {
using namespace io;

namespace {
// The game keeps its save slots in a single Controller Pak note. The
// directory entry is identified by publisher, game code, name and suffix.
// Block zero contains only 12 bytes of metadata; slots start on block one.
constexpr Address pak = revision(0x80095AF0,0x80095B50);
constexpr Address ready = revision(0x8008FE90,0x8008FEF0);
constexpr Address slot_bytes = pak-16;
constexpr Address slot_stride = pak-12;
constexpr Address slot_count = pak-8;
constexpr Address publisher = pak+0x68;
constexpr Address game_code = pak+0x6c;
constexpr Address note_name = pak+0x70;
constexpr Address suffix = pak+0x80;
constexpr uint16_t signature = 0x8246;
constexpr unsigned block_bytes = 32, header_bytes = 12, max_files = 16;
constexpr int failed = -5, replaced = -8;
constexpr uint32_t changed = 2;

constexpr Address detect = revision(0x80055964,0x800559B4);
constexpr Address lookup = revision(0x80056EB0,0x80056F00);
constexpr Address copy_name = revision(0x8007FB00,0x8007FB60);
constexpr Address count_files = revision(0x8007A050,0x8007A0B0);
constexpr Address find_note = revision(0x80079D80,0x80079DE0);
constexpr Address free_bytes = revision(0x80079F40,0x80079FA0);
constexpr Address allocate_note = revision(0x80079150,0x800791B0);
constexpr Address access_note = revision(0x800797A0,0x80079800);

uint32_t file_bytes(Frame& f) {
    const auto stride=f.mem.u32(slot_stride);
    const auto total=block_bytes+stride*f.mem.u32(slot_count);
    f.cpu.r3=extend(total);
    return total;
}

uint32_t read_blocks(Frame& f, uint32_t file, uint32_t offset, uint32_t size, Address buffer) {
    f.mem.put32(f.sp+16,size);
    f.mem.put32(f.sp+20,buffer);
    return f.call(access_note,pak,file,0,offset);
}

uint32_t write_blocks(Frame& f, uint32_t offset, uint32_t size) {
    f.mem.put32(f.sp+16,size);
    f.mem.put32(f.sp+20,f.sp+32);
    return f.call(access_note,pak,f.mem.u32(f.sp+0x224),1,offset);
}

int identify_accessory(Frame& f, uint32_t reason) {
    f.call(unlock);
    const auto accessory=f.call(detect,0,0);
    f.call(lock);
    if (reason==1) return accessory==2 ? -1 : -9;
    switch (accessory) {
    case 1: return -4;
    case 3: return -10;
    case 4: return -11;
    default: return -9;
    }
}

// Slot I/O notices a hot swap but must not continue with the new note.
// Reinitialization only tells the caller whether to reopen the directory.
int handle_change(Frame& f, Address queue, uint32_t status) {
    f.cpu.r4=extend(queue);
    if (status==changed && !f.call(init_pak,queue,pak,0)) return replaced;
    return failed;
}
} // namespace

void pak_find_file(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,64,32,6};
    const Address used=uint32_t(ctx->r4);
    f.mem.put32(used,max_files);
    int file=-1;
    f.live(used,file,pak,changed,f.sp+28,suffix);
    uint32_t status;
    do {
        status=f.call(count_files,pak,f.sp+24,used);
        ctx->r3=extend(status);
        if (!status) ctx->r4=extend(pak);
        if (!status && f.mem.s32(used)>0) {
            const auto company=f.mem.u16(publisher);
            const auto game=f.mem.u32(game_code);
            f.mem.put32(f.sp+16,suffix);
            f.mem.put32(f.sp+20,f.sp+28);
            status=f.call(find_note,pak,company,game,note_name);
            ctx->r3=extend(status);
            if (!status) file=f.mem.s32(f.sp+28);
            ctx->r4=extend(pak);
        } else if (status==changed) {
            const Address queue=f.call(get_queue);
            f.call(init_pak,queue,pak,0);
            ctx->r3=changed;
        }
    } while (status==changed);
    ctx->r2=extend(file);
}

void pak_open(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,128,88,9};
    const auto company=uint16_t(ctx->r6);
    const auto game=uint32_t(ctx->r7);
    const Address name=f.mem.u32(f.sp+144);
    const Address extension=f.mem.u32(f.sp+148);
    const auto size=f.mem.u32(f.sp+152);
    const auto slots=f.mem.u32(f.sp+156);
    const Address header=f.mem.u32(f.sp+160);
    f.mem.put32(f.sp+68,uint32_t(ctx->r4));
    f.mem.put32(f.sp+76,uint32_t(ctx->r5));
    f.call(lock);
    f.mem.put32(f.sp+84,f.call(get_queue));
    f.call(entry::fill,pak,0x68,0);
    f.mem.put16(publisher,company);
    f.mem.put32(game_code,game);
    f.mem.put32(slot_bytes,size);
    f.mem.put32(slot_count,slots);
    f.mem.put32(slot_stride,(size+31)&0xffe0);
    f.call(entry::fill,note_name,16,0);
    f.call(copy_name,note_name,name,16);
    f.call(entry::fill,suffix,4,0);
    f.call(copy_name,suffix,extension,1);
    if (header) f.call(entry::fill,header,header_bytes,0);

    int result=0;
    f.live(suffix,note_name,f.sp+24,1,changed,revision(0x80093DF0,0x80093E50),
           extension,result,header);
    uint32_t status;
    do {
        status=f.call(init_pak,f.mem.u32(f.sp+84),pak,0);
        ctx->r17=extend(status);
        switch (status) {
        case 0: {
            if (!f.mem.u32(f.sp+76)) break;
            const int32_t file=int32_t(f.call(lookup,f.sp+56));
            ctx->r5=extend(file);
            if (file>=0) {
                status=read_blocks(f,file,0,block_bytes,f.sp+24);
                if (status) break;
                ctx->r4=extend(f.sp+24);
                if (header) f.call(transfer,f.sp+24,header,header_bytes);
            } else {
                if (f.mem.s32(f.sp+56)>=int(max_files)) {
                    result=-2;
                    break;
                }
                if (f.call(free_bytes,pak,f.sp+60)) {
                    status=changed;
                    break;
                }
                const auto required=file_bytes(f);
                if (f.mem.u32(f.sp+60)<required) {
                    result=-7;
                    break;
                }
                result=-3; // no note yet, but a write can create one
            }
            f.mem.put32(ready,1);
            break;
        }
        case changed:
            if (f.mem.u32(f.sp+68)) {
                result=replaced;
                status=0;
            }
            break;
        case 1: case 4: case 11:
            result=identify_accessory(f,status);
            f.mem.put32(ready,0);
            break;
        case 10:
            result=failed;
            f.mem.put32(ready,0);
            break;
        default: break;
        }
    } while (status==changed);
    f.call(unlock);
    ctx->r2=extend(result);
}

void pak_read_header(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram,__func__};
    const auto active=mem.u32(ready);
    Frame f{ram,ctx,__func__,80,64,3};
    const Address header=uint32_t(ctx->r4);
    int result=failed;
    if (active) {
        ctx->r17=extend(result);
        ctx->r18=extend(header);
        f.call(lock);
        const int32_t file=int32_t(f.call(lookup,f.sp+56));
        ctx->r5=extend(file);
        ctx->r16=extend(f.sp+24);
        if (file>=0 && !read_blocks(f,file,0,block_bytes,f.sp+24)) {
            result=0;
            if (header) {
                f.call(transfer,f.sp+24,header,header_bytes);
                const auto magic=mem.u16(header);
                ctx->r3=extend(failed);
                if (magic!=signature) result=failed;
            }
        }
        f.call(unlock);
    }
    ctx->r2=extend(result);
}

void pak_read_slot(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram,__func__};
    const auto active=mem.u32(ready);
    Frame f{ram,ctx,__func__,0x238,0x220,5};
    const Address header=uint32_t(ctx->r4);
    const auto slot=uint32_t(ctx->r5);
    const Address destination=uint32_t(ctx->r6);
    ctx->r2=extend(failed);
    if (!active || slot>=mem.u32(slot_count)) return;
    if (!(mem.u8(header+3)&(1u<<(slot&31)))) return;

    int result=failed;
    f.call(lock);
    const auto queue=f.call(get_queue);
    f.live(slot,queue,pak,result,destination);
    const auto status=f.call(init_pak,queue,pak,0);
    ctx->r3=extend(status);
    if (status) {
        result=handle_change(f,queue,status);
    } else {
        const int32_t file=int32_t(f.call(lookup,f.sp+0x218));
        ctx->r4=extend(pak);
        ctx->r5=extend(file);
        if (file>=0) {
            const uint32_t stride=mem.u32(slot_stride);
            ctx->r16=extend(f.sp+24);
            if (!read_blocks(f,file,block_bytes+slot*stride,stride,f.sp+24)) {
                ctx->r4=extend(f.sp+24);
                if (destination) f.call(transfer,f.sp+24,destination,mem.u32(slot_bytes));
                result=0;
            }
        }
    }
    f.call(unlock);
    ctx->r2=extend(result);
}

namespace {
bool find_or_allocate(Frame& f) {
    const Address output=f.sp+0x224;
    const uint32_t file=f.call(lookup,f.sp+0x220);
    f.mem.put32(output,file);
    if (int32_t(file)>=0) return true;

    const auto required=file_bytes(f);
    const auto company=f.mem.u16(publisher);
    const auto game=f.mem.u32(game_code);
    f.mem.put32(f.sp+16,suffix);
    f.mem.put32(f.sp+24,output);
    f.mem.put32(f.sp+20,required);
    if (f.call(allocate_note,pak,company,game,note_name)) f.mem.put32(output,~0u);
    return f.mem.s32(output)>=0;
}

int write_slot(Frame& f, Address header, int32_t slot, Address source) {
    const Address buffer=f.sp+32;
    if (!find_or_allocate(f)) return failed;
    // A negative index clears the used-slot mask. Preserve the original
    // signed offset arithmetic, even if the subsequent write is rejected.
    if (slot<0) {
        f.mem.put8(header+3,0);
    } else {
        const auto occupied=f.mem.u8(header+3)|(1u<<(slot&31));
        f.cpu.r3=extend(occupied);
        f.mem.put8(header+3,uint8_t(occupied));
    }
    f.mem.put16(header,signature);
    f.call(entry::fill,buffer,block_bytes,0);
    f.call(transfer,header,buffer,header_bytes);
    f.cpu.r16=extend(buffer);
    f.cpu.r17=extend(pak);
    const auto error=write_blocks(f,0,block_bytes);
    f.cpu.r4=extend(buffer);
    if (error) return failed;

    f.call(entry::fill,buffer,512,0);
    f.call(transfer,source,buffer,f.mem.u32(slot_bytes));
    const auto stride=f.mem.u32(slot_stride);
    const auto offset=block_bytes+stride*uint32_t(slot);
    return write_blocks(f,offset,stride) ? failed : 0;
}
} // namespace

void pak_write_slot(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram,__func__};
    const auto active=mem.u32(ready);
    Frame f{ram,ctx,__func__,0x248,0x228,6};
    const Address header=uint32_t(ctx->r4);
    const auto slot=int32_t(ctx->r5);
    const Address source=uint32_t(ctx->r6);
    ctx->r2=extend(failed);
    if (!active) return;
    const auto count=mem.u32(slot_count);
    ctx->r4=extend(count);
    ctx->r3=header!=0;
    if (slot>=int32_t(count) || !header || !source) return;
    const auto size=mem.u16(header+4);
    ctx->r3=size;
    if (size!=mem.u32(slot_bytes) || mem.u8(header+2)!=count) return;
    f.call(lock);
    const auto queue=f.call(get_queue);
    f.live(header,queue,pak,slot,failed,source);
    const auto status=f.call(init_pak,queue,pak,0);
    ctx->r3=extend(status);
    const auto result=status ? handle_change(f,queue,status) : write_slot(f,header,slot,source);
    f.call(unlock);
    ctx->r2=extend(result);
}

void pak_check_filesystem(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,0};
    f.call(revision(0x8007A420,0x8007A480),pak);
}
} // namespace recovered
