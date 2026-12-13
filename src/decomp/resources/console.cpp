#include "pfs.hpp"
#include <bit>
#include <cmath>

namespace recovered {
using namespace pfs;

void initialize_controller_ports(uint8_t* ram,recomp_context* ctx) {
    constexpr auto initialized=revision(0x80090930,0x80090990);
    constexpr auto port_count=revision(0x800BAFB8,0x800BB018);
    constexpr auto request=revision(0x800B3250,0x800B32B0);
    constexpr auto event_queue=revision(0x800C0D90,0x800C0DF0);
    constexpr auto event=revision(0x800BB9C4,0x800BBA24);
    const auto started=Memory{ram,__func__}.u32(initialized);
    Frame f{ram,ctx,__func__,128,96,7};
    if (started) {ctx->r2=0; return;}
    const Address queue=uint32_t(ctx->r4), connected=uint32_t(ctx->r5), ports=uint32_t(ctx->r6);
    const Address wait=f.sp+64, message=f.sp+88;
    f.mem.put32(initialized,1);
    const auto high=f.call(revision(0x80077BB0,0x80077C00));
    const auto low=uint32_t(ctx->r3);
    // Do not query the controllers until half a second after power on.
    constexpr unsigned settle=0x0165a0bc;
    if (!high && low<settle) {
        f.call(create_queue,wait,message,1);
        f.mem.put32(f.sp+16,0);
        f.mem.put32(f.sp+20,0);
        f.mem.put32(f.sp+24,wait);
        f.mem.put32(f.sp+28,message);
        f.call(revision(0x80077C40,0x80077C90),f.sp+32,message,0,settle-low);
        f.call(receive,wait,message,1);
    }
    f.mem.put8(port_count,4);
    f.call(revision(0x80076070,0x800760C0),0);
    f.call(serial_start,1,request);
    f.call(receive,queue,message,1);
    const auto error=f.call(serial_start,0,request);
    f.call(receive,queue,message,1);
    f.call(revision(0x80075FBC,0x8007600C),connected,ports);
    f.mem.put8(last_command,0);
    f.call(revision(0x80077750,0x800777A0));
    f.call(create_queue,event_queue,event,1);
    ctx->r2=extend(error);
}

void prepare_signal_task(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    constexpr Address task=revision(0x800B1A70,0x800B1AD0);
    constexpr Address start_dma=revision(0x8007D930,0x8007D990);
    constexpr Address imem=0x04001000, dmem_header=0x04000fc0;
    const Address source=uint32_t(ctx->r4);
    f.call(copy_bytes,source,task,64);
    // Translate microcode, data, output, and yield-buffer addresses.
    for (unsigned offset : {16,24,32,40,44,48,56}) {
        const Address guest=f.mem.u32(task+offset);
        if (guest) f.mem.put32(task+offset,f.call(revision(0x80076190,0x800761E0),guest));
    }
    if (f.mem.u32(task+4)&1) {
        const auto saved=f.mem.u32(task+56), size=f.mem.u32(task+60);
        f.mem.put32(task+24,saved);
        f.mem.put32(task+28,size);
        f.mem.put32(source+4,f.mem.u32(source+4)&~1u);
        ctx->r3=extend(0xa0000000);
        if (f.mem.u32(task+4)&4) {
            const auto resume=(f.mem.u32(source+56)+0xbfc)|0xa0000000u;
            f.mem.put32(task+16,f.mem.u32(resume));
        }
    }
    f.call(revision(0x8007C8B0,0x8007C910),task,64);
    f.call(revision(0x8007D8F0,0x8007D950),0x2b00);
    while (f.call(revision(0x8007D900,0x8007D960),imem)==~0u) {}
    while (f.call(start_dma,1,dmem_header,task,64)==~0u) {}
    while (f.call(revision(0x8007D8C0,0x8007D920))) {}
    do {
        const auto bootstrap=f.mem.u32(task+8);
        f.call(start_dma,1,imem,bootstrap,f.mem.u32(task+12));
    } while (ctx->r2==extend(-1));
}

namespace {
void install_vectors(Frame& f) {
    constexpr Address source=revision(0x8007B9B0,0x8007BA10);
    for (Address vector=0x80000000;vector<=0x80000180;vector+=128) {
        const auto first=f.mem.u32(source), second=f.mem.u32(source+4), third=f.mem.u32(source+8);
        f.mem.put32(vector,first);
        f.mem.put32(vector+4,second);
        f.mem.put32(vector+8,third);
        f.mem.put32(vector+12,f.mem.u32(source+12));
    }
    f.cpu.r6=extend(0x80000180);
    f.call(revision(0x8007C8B0,0x8007C910),0x80000000,0x190);
    f.call(revision(0x8007C830,0x8007C890),0x80000000,0x190);
}

void capture_bus_timing(Frame& f) {
    constexpr Address pi=0xa4600014;
    constexpr Address domains[]={revision(0x800BB71C,0x800BB77C),revision(0x800B3344,0x800B33A4)};
    std::array<uint32_t,8> values;
    for (unsigned i=0;i<8;++i) values[i]=f.mem.u32(pi+4*i);
    for (auto domain : domains) f.mem.put8(domain,7);
    for (unsigned i=0;i<2;++i) {
        const auto base=domains[i];
        f.mem.put8(base+1,uint8_t(values[4*i]));
        f.mem.put8(base+4,uint8_t(values[4*i+1]));
        f.mem.put8(base+2,uint8_t(values[4*i+2]));
        f.mem.put8(base+3,uint8_t(values[4*i+3]));
    }
    f.cpu.r3=extend(values[6]);
    f.call(revision(0x8007DC90,0x8007DCF0),values[5],values[0],values[1],values[2]);
    f.call(revision(0x8007DC30,0x8007DC90));
}
} // namespace

void initialize_console(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,24,0};
    constexpr Address pif=0x1fc007fc, clock=revision(0x80091B60,0x80091BC0);
    f.mem.put32(revision(0x800C0B70,0x800C0BD0),1);
    const auto flags=f.call(revision(0x8007D870,0x8007D8D0));
    f.call(revision(0x8007D8A0,0x8007D900),flags|0x20000000u);
    f.call(revision(0x8007D890,0x8007D8F0),0x01000800);
    f.call(revision(0x8007D8B0,0x8007D910),0x04900000);
    while (f.call(revision(0x8007D9C0,0x8007DA20),pif,f.sp+16)) {}
    while (f.call(revision(0x8007DA10,0x8007DA70),pif,f.mem.u32(f.sp+16)|8)) {}
    install_vectors(f);
    capture_bus_timing(f);
    const auto high=f.mem.u32(clock), low=f.mem.u32(clock+4);
    const uint64_t scaled=((uint64_t(high)<<32)|low)*3;
    f.call(revision(0x8007FF80,0x8007FFE0),uint32_t(scaled>>32),uint32_t(scaled),0,4);
    const auto warm=f.mem.u32(0x8000030c);
    f.mem.put32(clock,uint32_t(ctx->r2));
    f.mem.put32(clock+4,uint32_t(ctx->r3));
    ctx->r4=extend(warm);
    if (!warm) f.call(revision(0x800763A0,0x800763F0),0x8000031c,64);
    const auto standard=f.mem.u32(0x80000300);
    ctx->r3=extend(standard);
    f.mem.put32(clock+8,standard==0 ? 0x02f5b2d2 : standard==2 ? 0x02e6025c : 0x02e6d354);
    const auto cause=f.call(revision(0x8007D850,0x8007D8B0));
    ctx->r3=extend(0xa4500000);
    if (cause&0x1000) {
        f.permanent=true;
        pause_self(ram);
        f.permanent=false;
    }
    ctx->r3=extend(0xa4500008);
    f.mem.put32(0xa4500008,1);
    f.mem.put32(0xa4500010,0x3fff);
    f.mem.put32(0xa4500014,15);
    ctx->r2=15;
}

void console_post_init(uint8_t*,recomp_context*) {}

void destroy_system_thread(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,16,2};
    constexpr auto active=revision(0x8009097C,0x800909DC);
    constexpr auto current=active+4;
    Address target=uint32_t(ctx->r4);
    const auto mask=f.call(revision(0x8007C320,0x8007C380));
    if (!target) {
        target=f.mem.u32(current);
    } else {
        const auto state=f.mem.u16(target+16);
        ctx->r3=state;
        if (state!=1) f.call(revision(0x80077B20,0x80077B70),f.mem.u32(target+8),target);
    }
    Address node=f.mem.u32(active);
    if (node==target) {
        f.mem.put32(active,f.mem.u32(target+12));
    } else {
        ctx->r3=extend(-1);
        while (f.mem.s32(node+4)!=-1) {
            const auto next=f.mem.u32(node+12);
            if (next==target) {
                f.mem.put32(node+12,f.mem.u32(target+12));
                break;
            }
            node=next;
        }
    }
    if (target==f.mem.u32(current)) f.call(revision(0x8007C194,0x8007C1F4),node);
    f.call(revision(0x8007C390,0x8007C3F0),mask);
}

void initialize_video_contexts(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    constexpr auto current=revision(0x80091C00,0x80091C60);
    constexpr auto next=current+48;
    constexpr auto scanline=0xa4400010;
    f.call(revision(0x800763A0,0x800763F0),current,96);
    const auto standard=f.mem.u32(0x80000300);
    f.mem.put32(current+96,current);
    f.mem.put16(next+2,1);
    f.mem.put16(current+2,1);
    f.mem.put32(current+100,next);
    f.mem.put32(next+4,0x80000000);
    f.mem.put32(current+4,0x80000000);
    f.mem.put32(next+8,current+(standard==0 ? 0xc0 : standard==2 ? 0x110 : 0x70));
    const auto pending=f.mem.u32(current+100);
    const auto mode=f.mem.u32(pending+8);
    f.mem.put16(pending,32);
    f.mem.put32(pending+12,f.mem.u32(mode+4));
    ctx->r3=extend(pending);
    if (f.mem.u32(scanline)>=11) {
        ctx->r3=extend(scanline);
        while (f.mem.u32(scanline)>=11) {}
    }
    f.mem.put32(0xa4400000,0);
    f.call(revision(0x800787D0,0x80078820),scanline);
}

namespace {
// Coefficients live in the guest constant pool. Deliberately keep each
// product and sum in double precision until the final single conversion.
constexpr Address sine_pool=revision(0x800943B8,0x80094418);
double coefficient(Memory m,unsigned offset) {
    const auto at=sine_pool+offset;
    const auto high=m.u32(at);
    return std::bit_cast<double>((uint64_t(high)<<32)|m.u32(at+4));
}
double sine_kernel(Memory m,double x) {
    const double square=x*x;
    double series=coefficient(m,24)*square;
    series=(series+coefficient(m,16))*square;
    series=(series+coefficient(m,8))*square;
    series+=coefficient(m,0);
    return x+(x*square)*series;
}
} // namespace

void sine_single(uint8_t* ram,recomp_context* ctx) {
    Memory m{ram,__func__};
    const auto sp=uint32_t(ctx->r29);
    const float value=ctx->f12.fl;
    m.putf(sp,value);
    const auto exponent=(m.u32(sp)>>22)&0x1ff;
    ctx->r3=exponent;
    ctx->r2=0;
    if (exponent<0xe6) {
        ctx->f0.fl=value;
        ctx->r2=1;
    } else if (exponent<0xff) {
        ctx->f0.d=sine_kernel(m,double(value));
        ctx->f0.fl=float(ctx->f0.d);
    } else if (exponent<0x136) {
        const double turns=double(value)*coefficient(m,32);
        const double rounded=turns>=0 ? turns+coefficient(m,64) : turns-coefficient(m,72);
        const auto n=int32_t(TRUNC_W_D(rounded));
        ctx->r3=extend(n);
        const auto major=n*coefficient(m,40);
        const auto minor=n*coefficient(m,48);
        ctx->f0.d=sine_kernel(m,(double(value)-major)-minor);
        ctx->r2=n&1;
        ctx->f0.fl=ctx->r2 ? -float(ctx->f0.d) : float(ctx->f0.d);
    } else {
        ctx->f0.fl=m.f32(sine_pool+(std::isnan(value) ? 216 : 56));
    }
}
} // namespace recovered
