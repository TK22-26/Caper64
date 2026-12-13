#include "pfs.hpp"

namespace recovered {
using namespace pfs;

void serial_start_dma(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    constexpr Address si=0xa4800000;
    constexpr Address pif_ram=0x1fc007c0;
    const auto direction=uint32_t(ctx->r4);
    const auto packet=uint32_t(ctx->r5);
    if (f.mem.u32(si+24)&3) {
        ctx->r2=extend(-1);
        return;
    }
    if (direction==1) f.call(revision(0x8007C8B0,0x8007C910),packet,64);
    const auto physical=f.call(revision(0x80076190,0x800761E0),packet);
    f.mem.put32(si,physical);
    const auto trigger=si+(direction ? 16 : 4);
    ctx->r3=extend(trigger);
    f.mem.put32(trigger,pif_ram);
    if (!direction) f.call(revision(0x80075AC0,0x80075B10),packet,64);
    ctx->r2=0;
}

namespace {
// Six-byte status records have only one full word. The wire copy uses
// paired unaligned instructions on both sides, including aligned channels.
int copy_status(Memory m, Address src, Address dst) {
    const auto first=read_packet_word(m,src);
    const auto type=m.s8(src+4);
    const auto flags=m.u8(src+5);
    write_packet_word(m,dst,first);
    m.put8(dst+4,uint8_t(type));
    m.put8(dst+5,flags);
    return type;
}

// The motor command sent to PIF is 39 bytes plus its terminator. The
// driver fills the payload later, immediately before sending the packet.
void prepare_motor_packet(Frame& f, uint32_t channel) {
    const auto src=f.sp+48;
    Address dst=motor_packets+channel*64;
    f.mem.put8(src,0xff);
    f.mem.put8(src+1,35);
    f.mem.put8(src+2,1);
    f.mem.put8(src+3,3);
    f.mem.put8(src+4,0xc0);
    f.mem.put8(src+5,uint8_t(f.call(address_crc,0x600)));
    for (int32_t i=0;i<int32_t(channel);++i) f.mem.put8(dst++,0);
    const bool aligned=((src|dst)&3)==0;
    for (unsigned group : {0u,16u}) {
        std::array<gpr,4> words;
        for (unsigned i=0;i<4;++i) {
            const auto at=src+group+i*4;
            words[i]=aligned ? extend(f.mem.u32(at)) : read_packet_word(f.mem,at);
        }
        for (unsigned i=0;i<4;++i) {
            const auto at=dst+group+i*4;
            if (aligned) f.mem.put32(at,uint32_t(words[i]));
            else write_packet_word(f.mem,at,words[i]);
        }
    }
    const auto word=read_packet_word(f.mem,src+32);
    const auto tail=f.mem.s8(src+36);
    const auto last=f.mem.u8(src+37);
    const auto crc=f.mem.u8(src+38);
    f.cpu.r3=extend(tail);
    write_packet_word(f.mem,dst+32,word);
    f.mem.put8(dst+36,uint8_t(tail));
    f.mem.put8(dst+37,last);
    f.mem.put8(dst+38,crc);
    f.mem.put8(dst+39,0xfe);
}
} // namespace

void transfer_pak_initialize(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,88,64,5};
    const Address queue=uint32_t(ctx->r4), handle=uint32_t(ctx->r5);
    const auto channel=uint32_t(ctx->r6);
    const Address buffer=f.sp+32;
    f.mem.put32(handle,0);
    auto pattern=[&](uint8_t byte) {
        for (unsigned i=32;i>0;--i) f.mem.put8(buffer+i-1,byte);
        ctx->r3=extend(buffer-1);
    };
    auto write=[&]() {
        f.mem.put32(f.sp+16,0);
        return f.call(write_block,queue,channel,bank_control,buffer);
    };
    auto error=[&](uint32_t status) {
        if (status==swap_error) ctx->r2=transfer_error;
        return status!=0;
    };
    auto read=[&]() {return error(f.call(read_block,queue,channel,bank_control,buffer));};
    pattern(0xfe);
    if (write()==swap_error) write();
    if (ctx->r2 || read()) return;
    ctx->r3=f.mem.u8(buffer+31);
    if (ctx->r3==0xfe) {ctx->r2=wrong_device; return;}
    pattern(0x84);
    if (error(write()) || read()) return;
    ctx->r3=f.mem.u8(buffer+31);
    if (ctx->r3!=0x84) {ctx->r2=wrong_device; return;}
    if (f.call(check_status,queue,channel)) return;
    constexpr auto timer=revision(0x800BB990,0x800BB9F0);
    constexpr auto wait=revision(0x800C08E0,0x800C0940);
    constexpr auto message=revision(0x800B9910,0x800B9970);
    f.call(create_queue,wait,message,1);
    f.mem.put32(f.sp+16,0);
    f.mem.put32(f.sp+20,0);
    f.mem.put32(f.sp+24,wait);
    f.mem.put32(f.sp+28,message);
    f.call(revision(0x80077C40,0x80077C90),timer,message,0,0x895440);
    f.call(receive,wait,0,1);
    f.mem.put32(handle,16);
    f.mem.put8(handle+0x65,0x84);
    f.mem.put8(handle+0x64,0xff);
    f.mem.put32(handle+4,queue);
    f.mem.put32(handle+8,channel);
    f.mem.put32(handle+0x4c,0xff);
    f.mem.put32(handle+0x50,0xff);
    ctx->r2=0;
    ctx->r3=0xff;
}

void rumble_initialize(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,120,96,4};
    const Address queue=uint32_t(ctx->r4);
    const Address handle=uint32_t(ctx->r5);
    const auto channel=uint32_t(ctx->r6);
    f.mem.put32(handle+4,queue);
    f.mem.put32(handle+8,channel);
    f.mem.put8(handle+0x65,0xff);
    f.mem.put32(handle,0);
    if (f.call(choose_bank,handle,0xfe)==swap_error) f.call(choose_bank,handle,0x80);
    if (ctx->r2) return;
    auto failed=[&](uint32_t status) {
        if (status==swap_error) ctx->r2=transfer_error;
        return status!=0;
    };
    if (failed(f.call(read_block,queue,channel,bank_control,f.sp+16))) return;
    ctx->r3=f.mem.u8(f.sp+47);
    if (ctx->r3==0xfe) {
        ctx->r2=wrong_device;
        return;
    }
    if (failed(f.call(choose_bank,handle,0x80))) return;
    if (failed(f.call(read_block,queue,channel,bank_control,f.sp+16))) return;
    ctx->r3=f.mem.u8(f.sp+47);
    if (ctx->r3!=0x80) {
        ctx->r2=wrong_device;
        return;
    }
    if (!(f.mem.u32(handle)&8)) prepare_motor_packet(f,channel);
    f.mem.put32(handle,8);
    ctx->r2=0;
}

void rumble_send(uint8_t* ram, recomp_context* ctx) {
    Session f{ram,ctx,__func__,40,16,4};
    const auto power=uint32_t(ctx->r5);
    const auto packet=motor_packets+64*f.channel();
    ctx->r3=f.mem.u32(f.handle)&8;
    if (!ctx->r3) {
        ctx->r2=uninitialized;
        return;
    }
    f.call(serial_acquire,motor_packets);
    f.mem.put32(motor_packets+64*f.channel()+60,1);
    const auto command=packet+f.channel();
    for (unsigned i=32;i>0;--i) f.mem.put8(command+5+i,uint8_t(power));
    ctx->r3=extend(-1);
    const auto outgoing=motor_packets+64*f.channel();
    f.mem.put8(last_command,0xfe);
    f.call(serial_start,1,outgoing);
    f.call(receive,f.queue(),0,1);
    f.call(serial_start,0,motor_packets+64*f.channel());
    f.call(receive,f.queue(),0,1);
    uint32_t error=f.mem.u8(command+2)&0xc0;
    if (!error) {
        const auto crc=f.mem.u8(command+38);
        if (power) ctx->r3=crc;
        if (crc!=(power ? 0xeb : 0)) error=transfer_error;
    }
    f.call(serial_release);
    ctx->r2=error;
}

void pfs_pack_status(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,16,0,0,false};
    const auto channel=int32_t(ctx->r4);
    f.mem.put8(last_command,0xfe);
    f.mem.put32(packets+60,1);
    f.mem.put8(f.sp,1);
    f.mem.put8(f.sp+1,3);
    f.mem.put8(f.sp+2,uint8_t(ctx->r5));
    for (unsigned i=3;i<=5;++i) f.mem.put8(f.sp+i,0xff);
    Address out=packets;
    for (int i=0;i<channel;++i) f.mem.put8(out++,0);
    ctx->r3=extend(copy_status(f.mem,f.sp,out));
    f.mem.put8(out+6,0xfe);
    ctx->r2=0xfe;
}

void pfs_unpack_status(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,16,0,0,false};
    const auto channel=int32_t(ctx->r4);
    const Address status=uint32_t(ctx->r5);
    ctx->r3=extend(copy_status(f.mem,packets+(channel>0 ? channel : 0),f.sp));
    const uint8_t error=(f.mem.u8(f.sp+1)&0xc0)>>4;
    f.mem.put8(status+3,error);
    ctx->r2=error;
    if (error) return;
    const auto high=f.mem.u8(f.sp+4);
    const auto type=(high<<8)|f.mem.u8(f.sp+3);
    ctx->r3=type;
    f.mem.put16(status,uint16_t(type));
    ctx->r2=f.mem.u8(f.sp+5);
    f.mem.put8(status+2,uint8_t(ctx->r2));
}

void pfs_status(uint8_t* ram, recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,32,4};
    const auto queue=uint32_t(ctx->r4);
    const auto channel=uint32_t(ctx->r5);
    f.mem.put8(cached_bank,0xfa);
    f.call(revision(0x8007A570,0x8007A5D0),channel,0);
    f.call(serial_start,1,packets);
    f.call(receive,queue,f.sp+24,1);
    const auto error=f.call(serial_start,0,packets);
    f.call(receive,queue,f.sp+24,1);
    f.call(revision(0x8007A604,0x8007A664),channel,f.sp+16);
    ctx->r3=f.mem.u8(f.sp+18);
    if ((ctx->r3&3)==3) {
        ctx->r2=swap_error;
        return;
    }
    ctx->r3=0x100;
    if ((f.mem.u16(f.sp+18)&0x1ff)!=0x100) {
        ctx->r2=1;
        return;
    }
    ctx->r3=f.mem.u8(f.sp+18)&4;
    ctx->r2=extend(ctx->r3 ? transfer_error : error);
}

void pfs_select_bank(uint8_t* ram, recomp_context* ctx) {
    Session f{ram,ctx,__func__,72,56,2};
    const auto bank=uint8_t(ctx->r5);
    for (unsigned i=32;i>0;--i) f.mem.put8(f.sp+23+i,bank);
    ctx->r3=extend(-1);
    if (!f.write(bank_control,f.sp+24)) f.mem.put8(f.handle+0x65,bank);
}

void pfs_probe_writable(uint8_t* ram, recomp_context* ctx) {
    Session f{ram,ctx,__func__,136,120,2};
    const Address pattern=f.sp+24, copy=f.sp+56, backup=f.sp+88;
    ctx->r16=extend(f.handle);
    if (f.select(0)) return;
    const auto initial=f.read(0,backup);
    ctx->r3=extend(pattern+31);
    if (initial) return;
    for (unsigned i=32;i>0;--i) f.mem.put8(pattern+i-1,uint8_t(i-1));
    ctx->r3=extend(pattern-1);
    if (f.write(0,pattern)) return;
    if (f.read(0,copy)) return;
    if (f.call(compare_bytes,pattern,copy,32)) {
        ctx->r2=wrong_device;
        return;
    }
    f.write(0,backup);
}

void pfs_refresh(uint8_t* ram, recomp_context* ctx) {
    Session f{ram,ctx,__func__,24,16,1};
    if (!(f.mem.u32(f.handle)&5)) {
        ctx->r2=uninitialized;
        return;
    }
    if (!f.call(revision(0x8007ABC8,0x8007AC28))) {
        ctx->r3=extend(~4u);
        f.mem.put32(f.handle,f.mem.u32(f.handle)&~4u);
    }
}

void pfs_sum(uint8_t* ram, recomp_context* ctx) {
    Memory m{ram,__func__};
    const auto src=uint32_t(ctx->r4);
    const auto length=int32_t(ctx->r5);
    uint32_t sum=0;
    int i=0;
    for (;i<length;++i) sum+=m.u8(src+i);
    ctx->r2=sum&0xffff;
    ctx->r3=i;
}

void pfs_id_checksum(uint8_t* ram, recomp_context* ctx) {
    Memory m{ram,__func__};
    const Address id=uint32_t(ctx->r4), sum=uint32_t(ctx->r5), inverse=uint32_t(ctx->r6);
    ctx->r7=extend(id+28);
    m.put16(inverse,0);
    m.put16(sum,0);
    for (unsigned i=0;i<28;i+=2) {
        const uint32_t word=m.u16(id+i);
        m.put16(sum,uint16_t(m.u16(sum)+word));
        ctx->r3=extend(~word);
        m.put16(inverse,uint16_t(m.u16(inverse)+~word));
    }
    ctx->r2=0;
}

void pfs_check_id(uint8_t* ram, recomp_context* ctx) {
    Session f{ram,ctx,__func__,56,48,1};
    ctx->r16=extend(f.handle);
    // A swap can be reported by either operation, so retry each once.
    if (f.mem.u8(f.handle+0x65)) {
        if (f.select(0)==swap_error) f.select(0);
        ctx->r3=ctx->r2;
        if (ctx->r2) return;
    }
    if (f.read(1,f.sp+16)==swap_error) f.read(1,f.sp+16);
    ctx->r3=ctx->r2;
    if (!ctx->r2) ctx->r2=f.call(compare_bytes,f.handle+12,f.sp+16,32) ? swap_error : 0;
}
} // namespace recovered
