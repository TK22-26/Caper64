#include "resource_calls.hpp"
#include <bit>
#include <algorithm>

namespace recovered {
namespace {
using namespace resources;
constexpr Address effect_parameters=revision(0x80090670,0x800906D0);
constexpr Address synth_driver=revision(0x80090920,0x80090980);
constexpr Address fx_constants=revision(0x80094200,0x80094260);
constexpr Address resample_limit=revision(0x80094310,0x80094370);
constexpr Address depth_scale=revision(0x80094360,0x800943C0);
constexpr Address heap_alloc=revision(0x80075340,0x80075390);
constexpr Address physical_address=revision(0x80076190,0x800761E0);
constexpr Address delay_read=revision(0x80074D70,0x80074DC0);
constexpr Address delay_write=revision(0x80074EE0,0x80074F30);

uint64_t read_long(Memory m,Address address) {
    const auto high=m.u32(address);
    return (uint64_t(high)<<32)|m.u32(address+4);
}
double constant(Memory m,Address address) {
    return std::bit_cast<double>(read_long(m,address));
}
struct SavedFloat {
    Memory m;
    Address slot;
    uint64_t& bits;
    SavedFloat(Frame& f,unsigned offset,uint64_t& value)
        : m(f.mem),slot(f.sp+offset),bits(value) {
        scooby_memory_write(m.ram,extend(slot),8,bits,m.caller);
    }
    ~SavedFloat() { bits=read_long(m,slot); }
};

// The audio command ABI uses two words. The address of the next command
// also doubles as the return value from the preceding filter in the chain.
struct Commands {
    Memory m;
    Address next;
    void emit(uint32_t op,uint32_t fields) {
        m.put32(next,op);
        m.put32(next+4,fields);
        next+=8;
    }
    void dma(Frame& f,uint32_t op,Address buffer) {
        m.put32(next,op);
        const auto physical=f.call(physical_address,buffer);
        m.put32(next+4,physical);
        next+=8;
    }
};
constexpr uint32_t set_buffer=0x08000000;
constexpr uint32_t clear_buffer=0x02000000;
constexpr uint32_t resample=0x05000000;
constexpr uint32_t mix=0x0c000000;
constexpr uint32_t move_buffer=0x0a000000;
constexpr uint32_t pair(uint32_t high,uint32_t low) {
    return (high<<16)|(low&65535);
}

void transfer_delay(Frame& f,bool writing) {
    auto& c=f.cpu;
    const auto m=f.mem;
    const auto effect=uint32_t(c.r4), dmem=uint32_t(c.r6), bytes=uint32_t(c.r7)*2;
    auto cursor=uint32_t(c.r5);
    Commands out{m,m.u32(f.sp+72)};
    const auto length=m.u32(effect+28)*2;
    const auto base=m.u32(effect+20);
    const auto end=base+length;
    if (cursor<base) cursor+=length;
    c.r5=extend(end);
    c.r6=extend(out.next);
    if (!writing) c.r7=extend(bytes);
    auto transfer=[&](Address data,uint32_t offset,uint32_t size) {
        if (writing) out.emit(set_buffer,pair(offset,size));
        else out.emit(set_buffer|(offset&65535),size&65535);
        out.dma(f,writing ? 0x06000000 : 0x04000000,data);
    };
    // A wrapped transfer splits at the end of the circular sample store.
    const bool wrapped=cursor+bytes>end;
    if (wrapped) {
        const auto head=(end-cursor)&~1u;
        c.r3=extend(writing ? head&65535 : length);
        transfer(cursor,dmem,head);
        c.r3=extend(out.next);
        transfer(m.u32(effect+20),dmem+head,(cursor+bytes-end)&~1u);
    } else {
        c.r3=extend(writing ? bytes&65535 : set_buffer);
        transfer(cursor,dmem,bytes);
    }
    if (!writing || wrapped) {
        c.r3=extend(writing ? out.next : bytes&65535);
        out.emit(set_buffer,bytes&65535);
    }
    c.r2=extend(out.next);
}
} // namespace

void audio_delay_read(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,16,9};
    transfer_delay(f,false);
}
void audio_delay_write(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,16,9};
    transfer_delay(f,true);
}

void audio_aux_bus_pull(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,80,40,9};
    const auto m=f.mem;
    const auto bus=uint32_t(ctx->r4), output=uint32_t(ctx->r5), samples=uint32_t(ctx->r6);
    Commands out{m,m.u32(f.sp+96)};
    m.put32(f.sp+28,uint32_t(ctx->r7));
    auto filters=m.u32(bus+28);
    const auto bytes=samples*2;
    out.emit(clear_buffer|0x440,bytes);
    out.emit(clear_buffer|0x580,bytes);
    ctx->r3=extend(bytes);
    for (int i=0;i<m.s32(bus+20);++i,filters+=4) {
        const auto filter=m.u32(filters);
        m.put32(f.sp+16,out.next);
        const auto source=m.u32(filters), stamp=m.u32(f.sp+28);
        out.next=f.call(m.u32(filter+4),source,output,samples,stamp);
        ctx->r3=extend(out.next+8);
        out.emit(set_buffer,bytes&65535);
        out.emit(mix|0x7fff,pair(0x6c0,0x440));
        out.emit(mix|0x7fff,pair(0x800,0x580));
    }
    ctx->r2=extend(out.next);
}

void audio_resampler_pull(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,64,32,4};
    const auto m=f.mem;
    Commands out{m,m.u32(f.sp+80)};
    const auto filter=uint32_t(ctx->r4), output=uint32_t(ctx->r5), samples=uint32_t(ctx->r6);
    SavedFloat saved{f,56,ctx->f20.u64};
    m.put16(f.sp+24,0x140);
    const auto source=m.u32(filter);
    if (samples) {
        const bool unity=m.u32(filter+28)!=0;
        auto needed=samples;
        if (!unity) {
            // Quantize the ratio before accumulating the input phase, as
            // the audio coprocessor sees a Q15 increment, not a float.
            const auto pitch=m.f32(filter+24);
            ctx->f0.d=double(pitch); // Subsequent single writes retain the upper word.
            if (constant(m,resample_limit)<ctx->f0.d) m.putf(filter+24,std::bit_cast<float>(0x3ffffeb0u));
            const auto ratio=float(int32_t(m.f32(filter+24)*32768.f))/32768.f;
            const auto delta=ratio*float(int32_t(samples));
            const auto phase=m.f32(filter+32)+delta;
            needed=uint32_t(int32_t(phase));
            ctx->f0.fl=float(int32_t(needed));
            m.putf(filter+24,ratio);
            m.putf(filter+32,phase-ctx->f0.fl);
        }
        m.put32(f.sp+16,out.next);
        out.next=f.call(m.u32(source+4),source,f.sp+24,needed);
        if (unity) {
            const auto input=uint32_t(m.s16(f.sp+24));
            const auto fields=pair(m.u16(output),samples*2);
            ctx->r3=extend(fields);
            out.emit(move_buffer|(input&0xffffff),fields);
        } else {
            const auto pitch=m.f32(filter+24);
            out.emit(set_buffer|m.u16(f.sp+24),pair(m.u16(output),samples*2));
            ctx->f0.fl=pitch*32768.f;
            const auto flags=uint32_t(m.u8(filter+39))<<16;
            ctx->r3=extend(resample);
            const auto step=uint32_t(int32_t(ctx->f0.fl))&65535;
            m.put32(out.next,resample|flags|step);
            const auto physical=f.call(physical_address,m.u32(filter+20));
            m.put32(out.next+4,physical);
            out.next+=8;
            m.put32(filter+36,0);
        }
    }
    ctx->r2=extend(out.next);
}

void audio_resampler_set(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,0};
    const auto m=f.mem;
    const auto filter=uint32_t(ctx->r4), op=uint32_t(ctx->r5), value=uint32_t(ctx->r6);
    ctx->r3=extend(filter);
    bool forward=false;
    switch (op) {
    case 1: m.put32(filter,value); break;
    case 4:
        m.put32(filter+32,0);
        m.put32(filter+36,1);
        m.put32(filter+48,0);
        m.put32(filter+28,0);
        forward=true;
        break;
    case 7: m.put32(filter+24,value); break;
    case 8: m.put32(filter+28,1); break;
    case 9:
        m.put32(filter+48,1);
        forward=true;
        break;
    default:
        forward=true;
    }
    if (forward) {
        const auto source=m.u32(filter);
        if (source) f.call(m.u32(source+8),source,op,op==4 || op==9 ? 0 : value,op-1);
    }
    ctx->r2=0;
}

namespace {
double oscillation(int32_t rate,int32_t sample_rate) {
    const auto hertz=double(float(rate)/1000.f);
    return (hertz+hertz)/sample_rate;
}

double modulation_depth(Memory m,int32_t depth,uint32_t delay,Address scale) {
    const auto ratio=double(float(depth))/constant(m,scale);
    double length=int32_t(delay);
    if (int32_t(delay)<0) length+=constant(m,scale+8);
    return ratio*length;
}

struct EffectBuilder {
    Frame& f;
    Memory m;
    Address effect, config, heap;
    Address parameters;

    Address allocate(uint32_t count,uint32_t size) const {
        m.put32(f.sp+16,size);
        return f.call(heap_alloc,0,0,heap,count);
    }
    void init_modulator(Address section,Address settings) const {
        if (!m.u32(settings+20)) {
            m.put32(section+36,0);
            return;
        }
        auto& fp=f.cpu.f0;
        fp.d=oscillation(m.s32(settings+20),m.s32(config+24));
        const auto distance=m.u32(section+4)-m.u32(section);
        m.putf(section+16,float(fp.d));
        fp.d=modulation_depth(m,m.s32(settings+24),distance,fx_constants+8);
        fp.fl=float(fp.d);
        m.put32(section+24,0);
        m.putf(section+20,1.f);
        m.putf(section+28,fp.fl);
        m.put32(section+36,allocate(1,52));
        const auto state=allocate(1,32);
        m.put32(m.u32(section+36)+20,state);
        m.put32(m.u32(section+36)+32,0);
        m.put32(m.u32(section+36)+36,1);
    }
    void init_lowpass(Address section,Address settings,double scale) const {
        if (!m.u32(settings+28)) {
            m.put32(section+32,0);
            return;
        }
        m.put32(section+32,allocate(1,48));
        const auto state=allocate(1,8);
        m.put32(m.u32(section+32)+40,state);
        m.put16(m.u32(section+32),uint16_t(m.u32(settings+28)));
        const auto filter=m.u32(section+32);
        const auto gain=m.s16(filter)>>1;
        m.put32(filter+44,1);
        m.put16(filter+2,uint16_t(0x4000-gain));
        for (int i=22;i>=8;i-=2) m.put16(filter+i,0);
        m.put16(filter+24,uint16_t(gain));
        // The first eight taps are zero. The next eight form a geometric
        // sequence in the same fixed-point domain as the pole parameter.
        const auto pole=double(gain)/scale;
        auto power=pole;
        for (int i=1;i<8;++i) {
            power*=pole;
            f.cpu.f0.d=power*scale;
            m.put16(filter+24+i*2,uint16_t(int32_t(f.cpu.f0.d)));
        }
    }
    void run() const {
        m.put8(effect+36,uint8_t(m.u32(parameters)));
        const auto count=m.u8(effect+36);
        m.put32(effect+28,m.u32(parameters+4));
        m.put32(effect+32,allocate(count,40));
        const auto samples=allocate(m.u32(effect+28),2);
        auto length=m.u32(effect+28);
        m.put32(effect+20,samples);
        m.put32(effect+24,samples);
        for (uint16_t i=0;i<length;++i) {
            m.put16(m.u32(effect+20)+2*i,0);
            length=m.u32(effect+28);
        }
        auto& c=f.cpu;
        c.r3=extend(length);
        c.r2=0;
        auto sections=m.u8(effect+36);
        if (!sections) return;
        const auto scale=constant(m,fx_constants);
        for (unsigned i=0;i<sections;++i) {
            const auto section=m.u32(effect+32)+i*40;
            const auto settings=parameters+8+i*32;
            m.put32(section,m.u32(settings));
            m.put32(section+4,m.u32(settings+4));
            m.put16(section+10,uint16_t(m.u32(settings+8)));
            m.put16(section+8,uint16_t(m.u32(settings+12)));
            m.put16(section+12,uint16_t(m.u32(settings+16)));
            init_modulator(section,settings);
            init_lowpass(section,settings,scale);
            sections=m.u8(effect+36);
            c.r3=sections;
            c.r2=i+1;
        }
    }
};
} // namespace

void audio_effect_initialize(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,72,24,8};
    const auto m=f.mem;
    SavedFloat saved{f,64,ctx->f20.u64};
    const auto effect=uint32_t(ctx->r4), config=uint32_t(ctx->r5), heap=uint32_t(ctx->r6);
    f.call(revision(0x800741A0,0x800741F0),effect,0,revision(0x80074954,0x800749A4),5);
    m.put32(effect+4,revision(0x800745E0,0x80074630));
    m.put32(effect+40,revision(0x80074968,0x800749B8));
    const auto type=m.u8(config+28);
    constexpr unsigned preset[]{0x168,0,0x68,0x118,0x140,0xf0};
    const auto parameters=type==6 ? m.u32(config+32) : effect_parameters+preset[type<6 ? type : 0];
    EffectBuilder{f,m,effect,config,heap,parameters}.run();
}

void audio_effect_set(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,0};
    const auto m=f.mem;
    const auto effect=uint32_t(ctx->r4);
    const auto id=int32_t(uint32_t(ctx->r5)-2);
    const auto offset=uint32_t(id/8)*40;
    const auto field=id%8;
    const auto value=m.u32(uint32_t(ctx->r6));
    ctx->r3=extend(id);
    if (field>=0) {
        const auto base=m.u32(effect+32);
        const auto section=base+offset;
        ctx->r3=extend(field<2 || field==7 ? section : base);
        switch (field) {
        case 0: case 1:
            m.put32(section+4*field,value&~7u);
            break;
        case 2: case 3: case 4: {
            constexpr uint32_t gains[]{10,8,12};
            m.put16(section+gains[field-2],uint16_t(value));
            break;
        }
        case 5:
            ctx->f0.d=oscillation(int32_t(value),m.s32(m.u32(synth_driver)+68));
            ctx->f0.fl=float(ctx->f0.d);
            m.putf(section+16,ctx->f0.fl);
            break;
        case 6: {
            const auto delay=m.u32(section+4)-m.u32(section);
            ctx->r3=extend(delay);
            ctx->f0.d=modulation_depth(m,int32_t(value),delay,depth_scale);
            ctx->f0.fl=float(ctx->f0.d);
            m.putf(section+28,ctx->f0.fl);
            break;
        }
        case 7:
            if (const auto filter=m.u32(section+32)) {
                m.put16(filter,uint16_t(value));
                const auto current=m.u32(m.u32(effect+32)+offset+32);
                f.call(revision(0x800720A0,0x800720F0),current,offset,value,field);
            }
            break;
        }
    }
    ctx->r2=0;
}

void audio_effect_tap(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,72,24,7};
    const auto m=f.mem;
    SavedFloat save22{f,64,ctx->f22.u64};
    SavedFloat save20{f,56,ctx->f20.u64};
    const auto effect=uint32_t(ctx->r4), section=uint32_t(ctx->r5);
    const auto destination=uint32_t(ctx->r6), samples=uint32_t(ctx->r7);
    const auto modulator=m.u32(section+36);
    Commands out{m,m.u32(f.sp+88)};
    ctx->r18=extend(section);
    ctx->r19=extend(out.next);
    ctx->r20=extend(effect);
    ctx->r21=extend(samples);
    ctx->r22=extend(destination);
    if (!modulator) {
        const auto delay=m.u32(section+4);
        const auto cursor=m.u32(effect+24);
        m.put32(f.sp+16,out.next);
        f.call(delay_read,effect,cursor-delay*2,destination,samples);
        return;
    }
    const auto distance=m.u32(section+4)-m.u32(section);
    f.call(revision(0x800750EC,0x8007513C),section,samples);
    const auto amount=ctx->f0.fl/float(int32_t(distance));
    const auto rounded=float(int32_t(amount*32768.f))/32768.f;
    ctx->f0.d=double(rounded);
    const auto ratio=float(constant(m,depth_scale+16)-ctx->f0.d);
    const auto state=m.u32(section+36);
    const auto advance=ratio*float(int32_t(samples));
    ctx->f0.fl=m.f32(state+32)+advance;
    const auto needed=int32_t(ctx->f0.fl);
    ctx->f0.fl-=float(needed);
    m.putf(state+32,ctx->f0.fl);
    const auto phase=m.u32(section+24), delay=m.u32(section+4);
    const auto input=m.u32(effect+24)+(phase-delay)*2;
    // Delay reads are doubleword-aligned. Skip the leading extra samples
    // when feeding the resampler, keeping the ring phase in sample units.
    const auto prefix=input&6;
    ctx->r3=extend(delay);
    f.live(prefix,needed);
    m.put32(f.sp+16,out.next);
    out.next=f.call(delay_read,effect,input-prefix,0x280,needed+(prefix>>1));
    out.emit(set_buffer|0x280|prefix,pair(destination,samples*2));
    const auto flags=uint32_t(m.u8(m.u32(section+36)+39))<<16;
    const auto pitch=int32_t(ratio*32768.f);
    ctx->f0.fl=std::bit_cast<float>(pitch);
    ctx->r3=extend(resample);
    m.put32(out.next,resample|flags|(pitch&65535));
    const auto physical=f.call(physical_address,m.u32(m.u32(section+36)+20));
    m.put32(out.next+4,physical);
    out.next+=8;
    m.put32(m.u32(section+36)+36,0);
    m.put32(section+24,m.u32(section+24)+needed-samples);
    ctx->r2=extend(out.next);
}

void audio_effect_pull(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,104,64,9};
    const auto m=f.mem;
    const auto effect=uint32_t(ctx->r4), samples=uint32_t(ctx->r6);
    Commands out{m,m.u32(f.sp+120)};
    const auto source=m.u32(effect);
    m.put16(f.sp+30,0);
    m.put32(f.sp+16,out.next);
    ctx->r18=extend(effect);
    ctx->r20=extend(samples);
    ctx->r21=0x140;
    ctx->r22=0;
    out.next=f.call(m.u32(source+4),source);
    // Collapse stereo aux input into a mono delay line. Each section
    // contributes independently to the wet signal in the second buffer.
    constexpr unsigned dry=0x6c0, wet=0x800;
    const auto bytes=samples*2;
    out.emit(set_buffer,bytes&65535);
    out.emit(mix|0xda83,pair(dry,dry));
    out.emit(mix|0x5a82,pair(wet,dry));
    auto process=[&](Address routine,Address target,uint32_t scratch) {
        m.put32(f.sp+16,out.next);
        out.next=f.call(routine,effect,target,scratch,samples);
    };
    ctx->r16=extend(bytes);
    process(delay_write,m.u32(effect+24),dry);
    out.emit(clear_buffer|wet,bytes);
    Address previous=0;
    unsigned input=0, output=0x140;
    auto count=m.u8(effect+36);
    for (unsigned i=0;i<count;) {
        const auto index=m.u16(f.sp+30);
        const auto section=m.u32(effect+32)+40*index;
        const auto delay=m.u32(section);
        const auto cursor=m.u32(effect+24);
        const auto from=cursor-2*delay, to=cursor-2*m.u32(section+4);
        if (from==previous) std::swap(input,output);
        f.live(ctx->r16,section,effect,from,samples,output,input,previous,to);
        if (from!=previous) process(delay_read,from,input);
        ctx->r16=output;
        process(revision(0x80074B58,0x80074BA8),section,output);
        if (const auto forward=m.u16(section+8)) {
            out.emit(mix|forward,pair(input,output));
            if (!m.u32(section+36) && !m.u32(section+32)) process(delay_write,to,output);
        }
        if (const auto feedback=m.u16(section+10)) {
            out.emit(mix|feedback,pair(output,input));
            process(delay_write,from,input);
        }
        if (const auto filter=m.u32(section+32))
            out.next=f.call(revision(0x80075050,0x800750A0),filter,output,samples,out.next);
        if (!m.u32(section+36)) process(delay_write,to,output);
        if (const auto gain=m.u16(section+12)) out.emit(mix|gain,pair(output,wet));
        i=m.u16(f.sp+30)+1;
        const auto next=m.u32(section+4);
        previous=m.u32(effect+24)+2*next;
        m.put16(f.sp+30,uint16_t(i));
        count=m.u8(effect+36);
    }
    const auto cursor=m.u32(effect+24)+bytes;
    const auto length=m.u32(effect+28)*2;
    const auto end=m.u32(effect+20)+length;
    m.put32(effect+24,cursor);
    if (cursor>end) m.put32(effect+24,cursor-length);
    const auto fields=pair(dry,bytes);
    out.emit(move_buffer|wet,fields);
    ctx->r3=extend(fields);
    ctx->r2=extend(out.next);
}

void audio_synth_initialize(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,80,40,8};
    const auto m=f.mem;
    const auto synth=uint32_t(ctx->r4), config=uint32_t(ctx->r5);
    const auto heap=m.u32(config+20);
    auto allocate=[&](uint32_t count,uint32_t size) {
        m.put32(f.sp+16,size);
        return f.call(heap_alloc,0,0,heap,count);
    };
    m.put32(synth,0);
    const auto voices=m.u32(config+4);
    m.put32(synth+32,0);
    m.put32(synth+28,0);
    m.put32(synth+60,voices);
    const auto rate=m.u32(config+24);
    m.put32(synth+72,160);
    m.put32(synth+68,rate);
    ctx->r3=extend(rate);
    m.put32(synth+36,m.u32(config+16));
    const auto sink=allocate(1,28);
    f.call(revision(0x80072888,0x800728D8),sink);
    m.put32(synth+56,sink);
    m.put32(synth+52,allocate(1,76));
    m.put32(synth+64,1);
    const auto aux_inputs=allocate(m.u32(config+4),4);
    f.call(revision(0x800727D0,0x80072820),m.u32(synth+52),aux_inputs,m.u32(config+4));
    m.put32(synth+48,allocate(1,32));
    const auto main_inputs=allocate(m.u32(config+4),4);
    f.call(revision(0x8007282C,0x8007287C),m.u32(synth+48),main_inputs,m.u32(config+4));
    if (m.u8(config+28)) f.call(revision(0x80075A20,0x80075A70),synth,0,config,heap);
    else f.call(revision(0x80074300,0x80074350),m.u32(synth+48),2,m.u32(synth+52));

    // Physical voices start in the free list, with one decoder, one
    // resampler, and one envelope mixer connected in that order.
    for (unsigned field : {4,8,20,24,12,16}) m.put32(synth+field,0);
    auto voice=allocate(m.u32(config+4),220);
    auto count=m.s32(config+4);
    ctx->r3=extend(count);
    for (int i=0;i<count;++i,voice+=220) {
        f.call(revision(0x800752AC,0x800752FC),voice,synth+4);
        m.put32(voice+8,0);
        const auto decoder=voice+16, converter=voice+88, envelope=voice+140;
        f.call(revision(0x80072694,0x800726E4),decoder,m.u32(synth+36),heap);
        f.call(revision(0x800730B0,0x80073100),decoder,1,0);
        f.call(revision(0x80072744,0x80072794),converter,heap);
        f.call(revision(0x8007451C,0x8007456C),converter,1,decoder);
        f.call(revision(0x800725DC,0x8007262C),envelope,heap);
        f.call(revision(0x800739F0,0x80073A40),envelope,1,converter);
        f.call(revision(0x800734BC,0x8007350C),m.u32(synth+52),2,envelope);
        m.put32(voice+12,envelope);
        count=m.s32(config+4);
    }
    f.call(revision(0x80075228,0x80075278),sink,1,m.u32(synth+48));
    auto update=allocate(m.u32(config+8),28);
    m.put32(synth+44,0);
    count=m.s32(config+8);
    ctx->r3=extend(count);
    for (int i=0;i<count;++i) {
        m.put32(update,m.u32(synth+44));
        m.put32(synth+44,update);
        count=m.s32(config+8);
        update+=28;
        ctx->r3=extend(update);
        ctx->r2=i+1<count;
    }
    m.put32(synth+40,heap);
}

void audio_synth_frame(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,72,32,9};
    const auto m=f.mem;
    const auto synth=m.u32(synth_driver), start=uint32_t(ctx->r4), count=uint32_t(ctx->r5);
    auto output=uint32_t(ctx->r6);
    auto remaining=int32_t(ctx->r7);
    const auto clients=m.u32(synth);
    m.put16(f.sp+28,0);
    Commands out{m,start};
    if (!clients) {
        m.put32(count,0);
        ctx->r2=extend(start);
        return;
    }

    // Advance each registered player up to the end of the requested
    // frame. Parameter events are quantized to 16-sample boundaries.
    auto schedule=[&] {
        const auto time=f.call(revision(0x800759B8,0x80075A08),synth,f.sp+24);
        const auto now=m.u32(synth+32);
        m.put32(synth+28,time);
        ctx->r3=extend(now);
        return int32_t(time-now)<remaining;
    };
    while (schedule()) {
        const auto event=m.u32(synth+28);
        const auto player=m.u32(f.sp+24);
        m.put32(synth+28,event&~15u);
        const auto delay=f.call(m.u32(player+8),player);
        const auto samples=f.call(revision(0x80075924,0x80075974),synth,delay);
        const auto current=m.u32(f.sp+24);
        const auto next=m.u32(current+16)+samples;
        ctx->r6=extend(current);
        m.put32(current+16,next);
    }
    m.put32(synth+28,m.u32(synth+28)&~15u);
    ctx->r3=extend(~15u);
    while (remaining>0) {
        const auto samples=std::min(remaining,m.s32(synth+72));
        out.emit(0x07000000,0);
        const auto sink=m.u32(synth+56);
        f.call(m.u32(sink+8),sink,6,output);
        m.put32(f.sp+16,out.next);
        out.next=f.call(m.u32(sink+4),sink,f.sp+28,samples,m.u32(synth+32));
        output+=samples*4;
        remaining-=samples;
        const auto next=m.u32(synth+32)+samples;
        ctx->r3=extend(next);
        m.put32(synth+32,next);
    }
    m.put32(count,uint32_t(int32_t(out.next-start)>>3));
    f.call(revision(0x80075890,0x800758E0),synth);
    ctx->r2=extend(out.next);
}
} // namespace recovered
