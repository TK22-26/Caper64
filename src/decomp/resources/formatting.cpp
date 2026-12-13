#include "resource_calls.hpp"
#include <bit>
#include <cmath>

namespace recovered {
using namespace resources;

namespace {
constexpr Address divide_signed=revision(0x8007FE10,0x8007FE70);
constexpr Address divide_pair=revision(0x8007F5A4,0x8007F604);
constexpr Address quotient=revision(0x8007FF80,0x8007FFE0);
constexpr Address remainder64=revision(0x8007FFA0,0x80080000);
constexpr Address copy_text=revision(0x800764A4,0x800764F4);
constexpr Address powers=revision(0x80094620,0x80094680);

uint64_t join_words(uint32_t high,uint32_t low) {return (uint64_t(high)<<32)|low;}
uint64_t read_pair(Memory m,Address at) {
    const auto high=m.u32(at);
    return join_words(high,m.u32(at+4));
}
void store_pair(Memory m,Address at,uint64_t value) {
    m.put32(at,uint32_t(value>>32));
    m.put32(at+4,uint32_t(value));
}

// Staged printf output: materialized text segments are interleaved with
// runs of zeros. The emitting routine uses six independent length fields.
struct Output : Frame {
    Address record;
    char specifier;
    Output(uint8_t* ram,recomp_context* ctx,const char* name,uint32_t bytes,uint32_t base,uint32_t count)
        : Frame(ram,ctx,name,bytes,base,count), record(uint32_t(ctx->r4)), specifier(char(ctx->r5)) {}
    Address destination() const {return mem.u32(record+8);}
    int32_t used() const {return mem.s32(record+20);}
    int32_t precision() const {return mem.s32(record+36);}
    uint32_t flags() const {return mem.u32(record+48);}
    void set_precision(int value) {mem.put32(record+36,value);}
    void set_used(int value) {mem.put32(record+20,value);}
    void append(uint8_t byte) {
        const auto index=used();
        const auto start=destination();
        set_used(index+1);
        mem.put8(start+index,byte);
    }
    bool show_point(int digits) const {return digits>0 || (flags()&8);}
    void copy(Address src,int count) {
        const auto dst=destination();
        call(copy_text,dst+used(),src,count);
    }
    void copy_fraction(Address src,int count) {
        copy(src,count);
        const auto position=used();
        const auto places=precision();
        set_used(position+count);
        mem.put32(record+24,places-count);
    }
    void leading_padding() {
        const auto options=flags()&0x14;
        cpu.r3=16;
        cpu.r2=options;
        if (options!=16) return;
        uint32_t total=mem.u32(record+12);
        for (unsigned field : {20,24,28,32}) total+=mem.u32(record+field);
        const auto width=mem.u32(record+40);
        cpu.r3=extend(total);
        cpu.r2=extend(width-total);
        if (int32_t(total)<int32_t(width)) mem.put32(record+16,width-total);
    }
};
} // namespace

void divide_long_pair(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,32,5};
    const auto dst=uint32_t(ctx->r4);
    const auto high=uint32_t(ctx->r6), low=uint32_t(ctx->r7);
    const auto divisor=read_pair(f.mem,f.sp+72);
    f.call(divide_signed,high,low,uint32_t(divisor>>32),uint32_t(divisor));
    auto result=join_words(uint32_t(ctx->r2),uint32_t(ctx->r3));
    auto rest=join_words(high,low)-divisor*result;
    store_pair(f.mem,f.sp+16,result);
    const auto negative=f.mem.s32(f.sp+16)<0;
    store_pair(f.mem,f.sp+24,rest);
    if (negative) {
        const auto upper=f.mem.s32(f.sp+24);
        if (upper>0 || (!upper && f.mem.u32(f.sp+28))) {
            store_pair(f.mem,f.sp+16,++result);
            rest-=divisor;
            store_pair(f.mem,f.sp+24,rest);
        }
    }
    const auto q=read_pair(f.mem,f.sp+16);
    const auto r=read_pair(f.mem,f.sp+24);
    store_pair(f.mem,dst,q);
    store_pair(f.mem,dst+8,r);
    ctx->r2=extend(dst);
    ctx->r3=extend(uint32_t(q));
}

void format_integer_digits(uint8_t* ram,recomp_context* ctx) {
    Output f{ram,ctx,__func__,96,64,7};
    const auto code=f.specifier;
    const Address digits=code=='X' ? revision(0x80091D74,0x80091DD4) : revision(0x80091D60,0x80091DC0);
    const auto radix=code=='o' ? 8u : (code=='x' || code=='X') ? 16u : 10u;
    const auto field=f.record;
    const bool signed_value=code=='d' || code=='i';
    auto number=read_pair(f.mem,field);
    ctx->r3=signed_value;
    if (signed_value && f.mem.s32(field)<0) number=0-number;
    const uint32_t hi=uint32_t(number>>32),lo=uint32_t(number);
    const Address buffer=f.sp+24;
    unsigned first=24;
    auto push=[&](uint32_t digit) {f.mem.put8(buffer+--first,f.mem.u8(digits+digit));};
    // Strip the least significant digit using unsigned arithmetic. Even
    // the largest unsigned input now fits the signed division helper.
    if (number || f.precision()!=0) {
        f.call(remainder64,hi,lo,0,radix);
        push(uint32_t(ctx->r3));
    }
    f.call(quotient,hi,lo,0,radix);
    f.mem.put32(field,uint32_t(ctx->r2));
    f.mem.put32(field+4,uint32_t(ctx->r3));
    for (;;) {
        const auto high=f.mem.s32(field);
        const bool positive=high>0 || (!high && f.mem.u32(field+4));
        ctx->r3=radix;
        if (!positive || !first) break;
        const auto input=read_pair(f.mem,field);
        store_pair(f.mem,f.sp+16,radix);
        f.call(divide_pair,f.sp+48,uint32_t(ctx->r5),uint32_t(input>>32),uint32_t(input));
        store_pair(f.mem,field,read_pair(f.mem,f.sp+48));
        push(uint32_t(read_pair(f.mem,f.sp+56)));
    }
    const auto destination=f.destination();
    f.set_used(24-first);
    f.call(copy_text,destination,buffer+first,24-first);
    const auto count=f.used();
    const auto places=f.precision();
    ctx->r2=extend(uint32_t(places)-uint32_t(count));
    if (count<places) f.mem.put32(field+16,uint32_t(ctx->r2));
    ctx->r3=16;
    ctx->r2=extend(f.precision());
    if (int32_t(ctx->r2)>=0) return;
    const auto options=f.flags()&0x14;
    ctx->r2=options;
    if (options!=16) return;
    const auto width=f.mem.u32(field+40);
    const auto prefix=f.mem.u32(field+12);
    const auto zeros=f.mem.u32(field+16);
    const auto extra=width-prefix-zeros-uint32_t(f.used());
    ctx->r3=extend(prefix);
    ctx->r2=extend(zeros+extra);
    if (int32_t(extra)>0) f.mem.put32(field+16,zeros+extra);
}

namespace {
void fixed_fields(Output& f,Address digits,int n,int exponent,bool general) {
    const int point=int16_t(exponent+1);
    if (general) {
        if (!(f.flags()&8) && n<f.precision()) f.set_precision(n);
        const auto places=f.precision()-point;
        f.set_precision(places);
        if (places<0) f.set_precision(0);
    }
    if (point<=0) {
        f.append('0');
        if (f.show_point(f.precision())) f.append('.');
        const auto precision=f.precision();
        const auto zeros=precision<-point ? precision : -point;
        const auto remaining=f.precision()-zeros;
        f.mem.put32(f.record+24,zeros);
        f.set_precision(remaining);
        const auto copied=remaining<n ? remaining : n;
        const auto start=f.destination();
        const auto offset=f.used();
        f.mem.put32(f.record+28,copied);
        f.call(copy_text,start+offset,digits,copied);
        f.mem.put32(f.record+32,f.precision()-copied);
    } else if (n<point) {
        f.copy(digits,n);
        const auto count=f.used();
        const auto places=f.precision();
        f.mem.put32(f.record+24,point-n);
        f.set_used(count+n);
        if (f.show_point(places)) {
            const auto start=f.destination();
            f.mem.put8(start+f.used(),'.');
            f.mem.put32(f.record+28,f.mem.u32(f.record+28)+1);
        }
        f.mem.put32(f.record+32,f.precision());
    } else {
        f.copy(digits,point);
        const auto count=f.used()+point;
        const auto places=f.precision();
        f.set_used(count);
        if (f.show_point(places)) {
            const auto start=f.destination();
            f.set_used(count+1);
            f.mem.put8(start+count,'.');
        }
        const auto remaining=f.precision();
        const auto fraction=int16_t(n-point);
        f.copy_fraction(digits+point,remaining<fraction ? remaining : fraction);
    }
}

void exponential_fields(Output& f,Address digits,int n,int exponent,bool general) {
    auto marker=f.specifier;
    if (general) {
        if (n<f.precision()) f.set_precision(n);
        const auto places=f.precision()-1;
        f.set_precision(places);
        if (places<0) f.set_precision(0);
        marker=marker=='g' ? 'e' : 'E';
    }
    const auto index=f.used();
    f.set_used(index+1);
    const auto base=f.destination();
    f.mem.put8(base+index,f.mem.u8(digits));
    if (f.show_point(f.precision())) f.append('.');
    const auto places=f.precision();
    if (places>0) {
        const auto available=int16_t(n-1);
        f.copy_fraction(digits+1,places<available ? places : available);
    }
    const auto start=f.destination();
    Address out=start+f.used();
    f.mem.put8(out++,uint8_t(marker));
    f.mem.put8(out++,exponent<0 ? '-' : '+');
    int power=int16_t(exponent<0 ? -exponent : exponent);
    // The exponent has at least two digits, and up to four.
    if (power>=100) {
        if (power>=1000) {
            f.mem.put8(out++,uint8_t('0'+power/1000));
            power%=1000;
        }
        f.mem.put8(out++,uint8_t('0'+power/100));
        power%=100;
    }
    f.mem.put8(out++,uint8_t('0'+power/10));
    f.mem.put8(out++,uint8_t('0'+power%10));
    const auto current=f.destination();
    f.mem.put32(f.record+28,out-(current+f.used()));
}
} // namespace

void format_real_fields(uint8_t* ram,recomp_context* ctx) {
    Output f{ram,ctx,__func__,48,16,6};
    const int exponent=int16_t(f.mem.u32(f.sp+64));
    Address digits=uint32_t(ctx->r6);
    int n=int16_t(ctx->r7);
    ctx->r7=extend(uint32_t(ctx->r7)<<16);
    if (n<=0) {n=1; digits=powers+96;}
    const bool general=f.specifier=='g' || f.specifier=='G';
    if (f.specifier=='f' || (general && exponent>=-4 && exponent<f.precision()))
        fixed_fields(f,digits,n,exponent,general);
    else
        exponential_fields(f,digits,n,exponent,general);
    f.leading_padding();
}

namespace {
struct RealOutput : Output {
    Address exponent, first;
    RealOutput(uint8_t* ram,recomp_context* ctx,const char* name)
        : Output(ram,ctx,name,128,72,6), exponent(sp+56), first(sp+24) {
        scooby_memory_write(ram,extend(sp+120),8,cpu.f24.u64,name);
        scooby_memory_write(ram,extend(sp+112),8,cpu.f22.u64,name);
        scooby_memory_write(ram,extend(sp+104),8,cpu.f20.u64,name);
    }
    ~RealOutput() {
        cpu.f24.u64=read_pair(mem,sp+120);
        cpu.f22.u64=read_pair(mem,sp+112);
        cpu.f20.u64=read_pair(mem,sp+104);
    }

    double constant(unsigned offset) {
        return std::bit_cast<double>(read_pair(mem,powers+offset));
    }

    void special(int kind) {
        const Address token=powers+(kind==2 ? 72 : 76);
        const auto out=destination();
        set_used(3);
        const auto a=mem.s8(token), b=mem.s8(token+1), c=mem.s8(token+2);
        mem.put8(out,uint8_t(a));
        mem.put8(out+1,uint8_t(b));
        mem.put8(out+2,uint8_t(c));
        cpu.r2=extend(a);
        cpu.r3=extend(b);
    }

    void scale() {
        cpu.f0.d=0.0;
        if (cpu.f20.d<0) cpu.f20.d=-cpu.f20.d;
        // Approximate log10(2) by 30103/100000 and choose a multiple of
        // four decimal places so each conversion fits an eight-digit group.
        const int estimate=(mem.s16(exponent)*30103)/100000-4;
        mem.put16(exponent,uint16_t(estimate));
        const int decimal=estimate&~3;
        if (!estimate) return;
        if (estimate>0) cpu.f2.d=constant(80);
        mem.put16(exponent,uint16_t(decimal));
        unsigned mask=unsigned(decimal<0 ? -decimal : decimal);
        for (unsigned step=0;mask;++step,mask>>=1) {
            if (!(mask&1)) continue;
            cpu.f0.d=constant(step*8);
            if (decimal<0) cpu.f20.d*=cpu.f0.d;
            else cpu.f2.d*=cpu.f0.d;
        }
        if (decimal>0) cpu.f20.d/=cpu.f2.d;
    }

    int generate() {
        auto remaining=precision()+(specifier=='f' ? 10+mem.s16(exponent) : 6);
        if (remaining>19) remaining=19;
        mem.put8(first,'0');
        Address end=++first;
        cpu.f24.d=0;
        cpu.f22.d=constant(88);
        while (cpu.f20.d>0 && remaining>0) {
            remaining-=8;
            auto value=int32_t(TRUNC_W_D(cpu.f20.d));
            cpu.f0.u32l=uint32_t(value);
            if (remaining>0) {
                cpu.f0.d=cpu.f20.d-double(value);
                cpu.f20.d=cpu.f0.d*cpu.f22.d;
            }
            for (int i=7;i>=0;--i) {
                uint8_t digit='0';
                if (value>0) {
                    call(revision(0x8007F520,0x8007F580),sp+64,value,10);
                    digit=uint8_t(digit+mem.u32(sp+68));
                    mem.put8(end+i,digit);
                    value=mem.s32(sp+64);
                } else {
                    mem.put8(end+i,digit);
                }
            }
            end+=8;
        }
        int available=int(end-first);
        const auto power=mem.u16(exponent);
        auto leading=mem.s8(first);
        mem.put16(exponent,uint16_t(power+7));
        while (leading=='0') {
            const auto p=mem.u16(exponent);
            mem.put16(exponent,uint16_t(p-1));
            leading=mem.s8(++first);
            --available;
        }
        return available;
    }

    int round_digits(int available) {
        int count=precision();
        const auto adjustment=specifier=='f' ? int(mem.s16(exponent)) : int(specifier=='e' || specifier=='E');
        count+=adjustment+int(specifier=='f');
        count=int16_t(count);
        if (count>available) count=available;
        if (count<=0) {
            cpu.r3=extend(adjustment);
            return count;
        }
        // Suppress trailing zeros, or propagate a carry through trailing
        // nines. A spare leading zero absorbs a carry into a new decade.
        const bool up=count<available && mem.s8(first+count)>='5';
        const auto trim=up ? '9' : '0';
        while (mem.s8(first+count-1)==trim) --count;
        const auto last=first+count-1;
        cpu.r3=extend(last);
        if (up) mem.put8(last,uint8_t(mem.u8(last)+1));
        if (!count) {
            --first;
            ++count;
            mem.put16(exponent,uint16_t(mem.u16(exponent)+1));
        }
        return count;
    }
};
} // namespace

void format_real_digits(uint8_t* ram,recomp_context* ctx) {
    RealOutput f{ram,ctx,__func__};
    const auto precision=f.precision();
    ctx->f20.u64=read_pair(f.mem,f.record);
    const bool general=f.specifier=='G' || f.specifier=='g';
    if (precision<0) f.set_precision(6);
    else if (!precision && general) f.set_precision(1);
    const auto kind=int16_t(f.call(revision(0x8007EE9C,0x8007EEFC),f.exponent,f.record));
    ctx->r3=extend(kind);
    if (kind>0) {f.special(kind); return;}
    int count=0;
    ctx->r7=0;
    if (!kind) {
        f.mem.put16(f.exponent,0);
    } else {
        f.scale();
        count=f.round_digits(f.generate());
    }
    f.mem.put32(f.sp+16,f.mem.s16(f.exponent));
    f.call(revision(0x8007EF34,0x8007EF94),f.record,int8_t(f.specifier),f.first,int16_t(count));
}
} // namespace recovered
