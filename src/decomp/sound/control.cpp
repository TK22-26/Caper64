#include "bridge.hpp"
#include <algorithm>

namespace recovered {
namespace {
constexpr auto globals=revision(0x800b0604,0x800b0664);
constexpr auto voices=globals+8;
constexpr auto primary=globals+0x24, secondary=globals+0x28;
constexpr auto mode=globals+0x2c, effect=globals+0x30, activeTable=globals+0x34;
constexpr auto first=globals+0x40, tail=globals+0x44, capacity=globals+0x48, commands=globals+0x4c;
constexpr auto enqueue=revision(0x8006a8b4,0x8006a904);
constexpr uint32_t voiceSize=0x13c;

void send_command(uint8_t* ram,recomp_context* c,unsigned opcode) {
    Memory m{ram,__func__};
    const auto frame=uint32_t(c->r29)-32;
    c->r29=extend(frame);
    m.put32(frame+20,c->r4);
    if (opcode==2) m.put32(effect,c->r4);
    m.put32(frame+24,c->r31);
    m.put8(frame+16,opcode);
    c->r4=extend(frame+16);
    invoke(enqueue,ram,c);
    c->r31=extend(m.u32(frame+24)); c->r29=extend(frame+32);
}
void query_source(uint8_t* ram,recomp_context* c,bool detail) {
    Memory m{ram,__func__};
    const uint32_t id=c->r4;
    c->r2=0;
    if (!id) return;
    const int32_t count=m.s32(globals);
    const auto array=m.u32(voices);
    c->r3=extend(count);
    if (count<=0) return;
    c->r3=extend(array+0x78);
    for (int i=0;i<count;i++) {
        const uint32_t voice=array+i*voiceSize;
        if (m.u32(voice+0x44)==id) {
            const auto bank=m.u32(voice+0x74);
            const auto source=bank ? bank : m.u32(voice+0x78);
            const unsigned field=detail ? (bank ? 32 : 20) : 8;
            c->r2=extend(m.u32(source+field));
            return;
        }
        c->r3=extend(c->r3+voiceSize);
    }
}
} // namespace

void adjust_voice_parameter(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const uint32_t id=c->r4;
    c->r2=0;
    if (!id) return;
    const auto value=std::clamp(int32_t(c->r5),0,127);
    int32_t count=m.s32(globals);
    const auto array=m.u32(voices);
    c->r3=extend(array);
    if (count<=0) return;
    uint32_t matches=0;
    auto cursor=array+0xcc;
    for (int i=0;i<count;++i,cursor+=voiceSize) {
        if (m.u32(cursor-0x88)==id) {
            ++matches;
            m.put8(cursor-1,value);
            m.put8(cursor,0xff);
        }
        count=m.s32(globals);
    }
    c->r3=extend(cursor);
    c->r2=matches;
}
void voice_source(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const uint32_t id=c->r4;
    c->r2=0;
    if (!id) return;
    const auto count=m.s32(globals);
    uint32_t cursor=m.u32(voices);
    c->r3=0;
    for (int i=0;i<count;++i,cursor+=voiceSize) {
        c->r3=i+1;
        if (m.u32(cursor+0x44)==id) {
            c->r2=extend(m.u32(cursor+0x7c));
            return;
        }
    }
}
void voice_source_field(uint8_t* ram,recomp_context* c) { query_source(ram,c,false); }
void voice_source_detail(uint8_t* ram,recomp_context* c) { query_source(ram,c,true); }

void init_sound_bank(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const auto frame=uint32_t(c->r29)-24;
    c->r29=extend(frame); m.put32(frame+16,c->r16); m.put32(frame+20,c->r31);
    c->r16=extend(c->r4);
    invoke(revision(0x8006bbe0,0x8006bc30),ram,c);
    c->r2=extend(m.u32(secondary));
    if (!c->r2) m.put32(secondary,c->r16);
    c->r31=extend(m.u32(frame+20)); c->r16=extend(m.u32(frame+16)); c->r29=extend(frame+24);
}
void select_primary_bank(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    if (c->r4 && m.s32(uint32_t(c->r4)+16)<0) m.put32(primary,c->r4);
    c->r2=extend(m.u32(primary));
}
void select_secondary_bank(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    if (!c->r4) return;
    c->r2=extend(m.u32(uint32_t(c->r4)+16));
    if (int32_t(c->r2)<0) m.put32(secondary,c->r4);
}
void secondary_bank(uint8_t* ram,recomp_context* c) { c->r2=extend(Memory{ram,__func__}.u32(secondary)); }
void set_sequence_table(uint8_t* ram,recomp_context* c) { Memory{ram,__func__}.put32(activeTable,c->r4); }
void set_alternate_table(uint8_t* ram,recomp_context* c) { Memory{ram,__func__}.put32(activeTable+4,c->r4); }
void get_sequence_table(uint8_t* ram,recomp_context* c) { c->r2=extend(Memory{ram,__func__}.u32(activeTable)); }
void set_table_data(uint8_t* ram,recomp_context* c) { Memory{ram,__func__}.put32(uint32_t(c->r4)+16,c->r5); }
void get_table_data(uint8_t* ram,recomp_context* c) { c->r2=extend(Memory{ram,__func__}.u32(uint32_t(c->r4)+16)); }
void set_audio_config(uint8_t* ram,recomp_context* c) { Memory{ram,__func__}.put32(revision(0x8009033c,0x8009039c),c->r4); }
void set_sequence_callback(uint8_t* ram,recomp_context* c) { Memory{ram,__func__}.put32(globals+0x3c,c->r4); }
void sequence_table_header(uint8_t* ram,recomp_context* c) { c->r2=extend(Memory{ram,__func__}.u32(uint32_t(c->r4)+4)); }

void relocate_sequence_table(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const uint32_t base=c->r4;
    c->r2=m.u32(base+12)&1;
    if (c->r2) return;
    if (!m.u32(activeTable)) m.put32(activeTable,base);
    const auto directory=m.u32(base+20);
    int32_t count=m.s32(base);
    m.put32(base+12,1); m.put32(base+16,0);
    c->r2=extend(base+directory); c->r3=1;
    m.put32(base+20,c->r2);
    for (int i=0;i<count;) {
        const uint32_t offset=base+24+8*i;
        m.put32(offset,base+m.u32(offset));
        count=m.s32(base);
        c->r2=++i<count;
        c->r3=extend(base+i*8);
    }
}

void queue_voice_flag(uint8_t* ram,recomp_context* c) { send_command(ram,c,0); }
void queue_clear_voice_flag(uint8_t* ram,recomp_context* c) { send_command(ram,c,1); }
void queue_effect_change(uint8_t* ram,recomp_context* c) { send_command(ram,c,2); }

void set_effect_mode(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const auto frame=uint32_t(c->r29)-32;
    c->r29=extend(frame);
    m.put32(frame+24,c->r16); m.put32(frame+28,c->r31);
    c->r16=extend(c->r4);
    c->r2=1;
    if (!c->r16) {
        c->r3=extend(m.u32(effect));
        m.put8(frame+16,2); m.put32(frame+20,c->r3); m.put32(effect,c->r3);
        c->r4=extend(frame+16);
        invoke(enqueue,ram,c);
    }
    if (c->r2) m.put32(mode,c->r16);
    c->r31=extend(m.u32(frame+28)); c->r16=extend(m.u32(frame+24)); c->r29=extend(frame+32);
}
void create_audio_queue(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const auto frame=uint32_t(c->r29)-24;
    c->r29=extend(frame);
    m.put32(frame+16,c->r16); m.put32(frame+20,c->r31);
    const int size=std::clamp(int32_t(c->r4),64,1024);
    c->r16=size; c->r4=8*size;
    invoke(revision(0x8006e1bc,0x8006e20c),ram,c);
    m.put32(commands,c->r2); m.put32(capacity,size);
    m.put32(tail,0); m.put32(first,0);
    c->r31=extend(m.u32(frame+20)); c->r16=extend(m.u32(frame+16)); c->r29=extend(frame+24);
}
void push_audio_command(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const uint32_t data=c->r4, index=m.u32(tail), size=m.u32(capacity);
    const auto frame=uint32_t(c->r29)-24;
    c->r29=extend(frame);
    m.put32(frame+16,c->r16);
    c->r3=extend(size);
    // The original performs a signed DIV and traps on invalid operands.
    const int32_t dividend=int32_t(index+1), divisor=int32_t(size);
    c->r2=extend(dividend);
    if (!divisor) { do_break(revision(0x8006a8e0,0x8006a930)); return; }
    if (dividend==INT32_MIN && divisor==-1) { do_break(revision(0x8006a8f8,0x8006a948)); return; }
    const uint32_t next=uint32_t(dividend%divisor);
    c->r16=extend(next);
    const auto consumer=m.u32(first);
    m.put32(frame+20,c->r31);
    if (next==consumer) c->r2=0;
    else {
        c->r4=extend(m.u32(commands)+8*index);
        c->r5=extend(data); c->r6=8;
        invoke(revision(0x8006e23c,0x8006e28c),ram,c);
        m.put32(tail,next);
        c->r2=1;
    }
    c->r31=extend(m.u32(frame+20)); c->r16=extend(m.u32(frame+16)); c->r29=extend(frame+24);
}
void process_audio_command(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const auto frame=uint32_t(c->r29)-24;
    c->r29=extend(frame);
    m.put32(frame+16,c->r31);
    const uint32_t data=c->r4;
    c->r3=m.u8(data);
    c->r2=c->r3<2;
    if (c->r3<2) {
        c->r4=extend(m.u32(data+4));
        c->r5=extend(-2u);
        c->r6=c->r3==0;
        invoke(revision(0x8006c60c,0x8006c65c),ram,c);
    } else {
        c->r2=2;
        if (c->r3==2) {
            c->r4=extend(m.u32(data+4));
            invoke(revision(0x8006d840,0x8006d890),ram,c);
        }
    }
    c->r31=extend(m.u32(frame+16)); c->r29=extend(frame+24);
}
void track_loop_end(uint8_t* ram,recomp_context* c) {
    Memory m{ram,__func__};
    const uint32_t track=c->r4;
    const auto level=m.u8(track+0xdb)-1;
    const uint32_t counter=track+0x120+level;
    const uint8_t remaining=m.u8(counter);
    c->r2=extend(c->r5);
    if (remaining!=255) {
        m.put8(counter,remaining-1);
        if (remaining==1) {
            m.put8(track+0xdb,level);
            c->r3=extend(-4u);
            return;
        }
    }
    const auto word=track+4*level, half=track+2*level;
    const auto position=m.u32(word+0xf0);
    const auto loop=m.u32(word+0xe0);
    const auto scale=m.f32(track+0x6c);
    m.put32(track+0x38,position);
    m.put32(track+0x34,m.u32(word+0x100));
    m.put8(track+0xbc,m.u8(track+0x124+level));
    m.put32(track+0x70,m.u32(word+0x128));
    const auto amplitude=m.f32(track+0x70);
    c->r3=m.u16(half+0x110);
    c->f0.fl=amplitude*scale;
    m.put16(track+0xa2,c->r3);
    m.put16(track+0xa4,m.u16(half+0x118));
    m.putf(track+0x24,c->f0.fl);
    c->r2=extend(loop);
}
} // namespace recovered
