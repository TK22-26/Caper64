#include "music.hpp"
#include <bit>

namespace recovered {
using namespace music;

namespace {
constexpr Address envelope_factor=revision(0x80093F30,0x80093F90);
constexpr Address read_note=revision(0x8006AC80,0x8006ACD0);
constexpr Address end_voice=revision(0x80070AE0,0x80070B30);

uint32_t read_value(Memory m,Address& stream) {
    const auto first=m.u8(stream++);
    return first&0x80 ? ((first&0x7f)<<8)|m.u8(stream++) : first;
}

void load_envelope(recomp_context& cpu,Track track,Address shape,bool percussion) {
    const auto t=track.base;
    const auto m=track.m;
    auto attack=m.u8(shape);
    if (!attack) attack=1;
    m.put8(t+0xbf,attack);
    m.put32(t+0x64,1024/attack);
    m.put8(t+0xc0,m.u8(shape+1));
    const auto decay=m.u8(shape+2);
    const auto coefficient=envelope_factor+(percussion ? 8 : 0);
    const auto high=m.u32(coefficient);
    const double factor=std::bit_cast<double>((uint64_t(high)<<32)|m.u32(coefficient+4));
    auto segment=[&](unsigned i,unsigned length) {
        const auto initial=m.u8(t+0xc0+i);
        m.put8(t+0xc6+i,uint8_t(length));
        const auto target=m.u8(shape+3+2*i);
        cpu.r3=target;
        m.put8(t+0xc1+i,target);
        const auto step=(factor/length)*(int(target)-int(initial));
        m.putf(t+0x58+i*4,float(step));
    };
    segment(0,decay);
    segment(1,m.u8(shape+4));
    const auto release=m.u8(shape+6);
    cpu.f0.d=double(release);
    if (percussion) cpu.r2=extend(m.u32(t+0x84)+uint32_t(cpu.r6));
    else {
        cpu.r6=release;
        cpu.r7=extend(shape);
    }
    m.put8(t+0xc8,release);
    m.putf(t+0x60,float(factor/release));
}

// A high bit in the velocity byte changes subsequent notes to use a
// constant velocity. Note lengths are either fixed or read in 7/15 bits.
void read_velocity(Track track,Address note,bool seeking,bool rest) {
    const auto t=track.base;
    const auto m=track.m;
    const auto explicit_velocity=m.u8(t+0xd2);
    track.stream(note+1);
    if (explicit_velocity) {
        track.stream(note+2);
        auto velocity=m.u8(note+1);
        if (seeking) m.put8(t+0xbb,velocity);
        if (velocity&0x80) {
            velocity&=0x7f;
            if (seeking) {
                m.put8(t+0xbb,velocity);
                velocity=m.u8(t+0xbb);
            }
            m.put8(t+0xd2,0);
            m.put8(t+0xd3,velocity);
        }
        if (!seeking && !rest) m.put8(t+0xbb,velocity);
    } else {
        m.put8(t+0xbb,m.u8(t+0xd3));
    }
}

void read_duration(Track track,bool seeking) {
    const auto t=track.base;
    const auto m=track.m;
    uint16_t duration=m.u16(t+0xac);
    const bool override_length=duration && m.u8(t+0xb7);
    if (!duration || override_length) {
        const auto at=track.stream();
        if (seeking || override_length) m.put8(t+0xb7,0);
        track.stream(at+1);
        duration=m.u8(at);
        if (duration&0x80) {
            track.stream(at+2);
            duration=uint16_t(((duration&0x7f)<<8)|m.u8(at+1));
        }
    }
    m.put16(t+0x9a,duration);
}

void seek_marker(Frame& f,Track track,uint32_t marker) {
    const auto t=track.base;
    const auto m=track.m;
    do {
        const auto stream=track.stream();
        const auto code=m.u8(stream);
        f.cpu.r5=extend(stream);
        if (code&0x80) {
            if (code==0xab && m.u8(stream+1)==marker) break;
            const auto command=m.u32(opcode_table+4*(code&0x7f));
            track.stream(f.call(command,t,stream+1));
        } else {
            read_velocity(track,stream,true,false);
            read_duration(track,true);
            const auto duration=m.u16(t+0x9a);
            m.put32(t+12,m.u32(t+12)+(duration<<8));
        }
    } while (track.stream());

    const auto time=m.u32(t+12);
    auto stream=track.stream();
    m.put32(t+0x3c,time);
    if (stream) {
        stream+=2;
        const auto delay=read_value(m,stream);
        f.cpu.r5=extend(stream);
        const auto position=m.u32(t+12);
        m.put16(t+0xaa,0);
        m.put16(t+0x9a,uint16_t(delay));
        track.stream(stream);
        m.put32(t+12,position-(delay<<8));
    }
    const auto cursor=m.u32(t+12);
    const auto pan=m.u32(t+0x38);
    f.cpu.r3=extend(pan);
    m.put32(t+0x40,cursor);
    if (pan) f.call(update_pan,t);
    if (m.u32(t+0x34)) f.call(update_volume,t);
}
} // namespace

void music_load_envelope(uint8_t* ram,recomp_context* ctx) {
    Track track{{ram,__func__},uint32_t(ctx->r4)};
    auto stream=uint32_t(ctx->r5);
    const auto index=read_value(track.m,stream);
    const auto shapes=track.m.u32(track.song()+24);
    load_envelope(*ctx,track,shapes+7*index,false);
    ctx->r2=extend(stream);
}

void music_initialize(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,32,4};
    const auto m=f.mem;
    const Address config=uint32_t(ctx->r4);
    const auto callback_arg=m.u32(config+64), options=m.u32(config);
    const auto n=m.u32(config+4)+control_tracks;
    const auto standard=m.u32(0x80000300);
    m.put32(revision(0x800B58E8,0x800B5948),callback_arg);
    m.put32(revision(0x800BBABC,0x800BBB1C),options);
    m.put32(track_count,n);
    m.put32(refresh,standard ? 60 : 50);
    const auto hz=m.u32(refresh);
    ctx->r3=extend(hz);
    const auto heap=m.u32(config+16), size=m.u32(config+20);
    m.put32(interval,1000000/hz);
    f.call(revision(0x8006E170,0x8006E1C0),heap,size);
    f.call(revision(0x8006DD00,0x8006DD50),m.u32(config+8));
    const auto mixer=f.call(music::allocate,(m.u32(track_count)-control_tracks)*voice_size);
    const auto count=m.u32(track_count);
    ctx->r3=extend(count);
    m.put32(voices,mixer);
    const auto records=f.call(music::allocate,count*track_size);
    const auto entries=m.u32(config+36);
    m.put32(tracks,records);
    m.put32(voiced_tracks,records+control_tracks*track_size);
    f.call(revision(0x8006A7D0,0x8006A820),entries);

    const auto bank=m.u32(config+24);
    m.put32(next_bank,0);
    m.put32(pointer_bank,0);
    if (bank) {
        ctx->r5=extend(m.u32(config+28));
        if (ctx->r5) f.call(revision(0x8006A454,0x8006A4A4),bank);
    }
    const auto sounds=m.u32(config+32);
    m.put32(next_effects,0);
    m.put32(effects,0);
    if (sounds) f.call(revision(0x8006A61C,0x8006A66C),sounds);
    const auto rate=m.u32(refresh);
    m.put32(callback,0);
    m.put32(output_mode,2);
    f.call(revision(0x8006DEB0,0x8006DF00),config,rate,2);
    f.call(revision(0x80069B64,0x80069BB4),3,0x7fff);

    constexpr auto client=track_count-20;
    m.put32(track_count+28,1);
    ctx->r3=0x12345678;
    m.put32(track_count+32,0x12345678);
    m.put32(client,0);
    m.put32(client+8,revision(0x8006A94C,0x8006A99C));
    m.put32(client+4,client);
    f.call(revision(0x800706E0,0x80070730),client);
    for (int i=0;i<m.s32(track_count);++i) {
        const auto offset=i*track_size;
        m.put8(m.u32(tracks)+offset+0xc9,0);
        f.call(revision(0x8006BE0C,0x8006BE5C),m.u32(tracks)+offset);
        m.put8(f.sp+20,0);
        const auto priority=m.u32(config+12);
        m.put16(f.sp+18,0);
        m.put16(f.sp+16,uint16_t(priority));
        if (i>=int(control_tracks)) {
            const auto voice=m.u32(voices)+(i-control_tracks)*voice_size;
            f.call(revision(0x80070730,0x80070780),voice,f.sp+16);
        }
    }
    f.call(revision(0x8006E1EC,0x8006E23C));
}

void music_start_song_at_marker(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,56,24,6};
    const auto song=uint32_t(ctx->r4), marker=uint32_t(ctx->r5);
    const auto id=f.call(song_start);
    Track track{f.mem,f.mem.u32(tracks)};
    auto count=f.mem.s32(track_count);
    ctx->r3=extend(count);
    for (int i=0;i<count;++i,track.advance()) {
        if (track.handle()==id && track.song()==song && track.stream()) seek_marker(f,track,marker);
        count=f.mem.s32(track_count);
    }
    f.call(resume,id);
    ctx->r2=extend(id);
}

namespace {
Address voice_for(Memory m,int index) {
    return m.u32(voices)+uint32_t(index)*voice_size;
}

void apply_mix(Frame& f,Address t,int index,bool reading) {
    const auto m=f.mem;
    const auto mix=m.u8(t+0xca);
    const auto previous=m.u8(t+0xcc);
    f.cpu.r3=mix;
    f.cpu.r2=128;
    if (mix==previous) return;
    const auto master=m.u8(t+0xcb);
    const auto level=master+(((128-master)*mix)>>7);
    m.put8(t+0xcc,mix);
    const auto mixer=m.u32(voices);
    if (reading) f.cpu.r3=extend(mixer);
    f.call(set_mix,mixer+uint32_t(index)*voice_size,uint8_t(level));
}

void sound_note(Frame& f,Track track,int index,uint8_t note) {
    auto& cpu=f.cpu;
    const auto m=f.mem;
    const auto t=track.base;
    const auto drums=m.u32(t+0x84);
    const auto bank=m.u32(t+0x7c);
    cpu.r3=extend(drums);
    if (drums) {
        const auto offset=6u*note;
        cpu.r6=offset;
        const auto sample=m.u16(drums+offset);
        const auto percussion=m.u32(t+0x84);
        m.put16(t+0xae,sample);
        const auto pan=m.u8(percussion+offset+4);
        const auto entry=m.u32(t+0x84)+offset;
        m.put8(t+0xbd,pan>>1);
        const auto song=track.song();
        const auto envelope=m.u16(entry+2);
        const auto shape=m.u32(song+24)+7*envelope;
        load_envelope(cpu,track,shape,true);
        cpu.r5=extend(shape);
        note=m.u8(uint32_t(cpu.r2)+5);
    }
    if (!m.u8(t+0xd6)) f.call(revision(0x8006B498,0x8006B4E8),t);
    if (m.u8(t+0xd4)) f.call(revision(0x8006B6E4,0x8006B734),t);
    const auto song=track.song();
    const auto patch=m.u16(t+0xae);
    const auto instruments=song ? m.u32(song+32) : m.u32(track.bank()+20);
    const auto sample=m.u16(instruments+2*patch);
    if (!m.u8(t+0xd7)) {
        const auto wave=m.u32(m.u32(bank+44)+4*sample);
        const auto active=m.u8(t+0xc9);
        m.put32(t+8,wave);
        if (active && m.u16(t+0xa0)) {
            const auto fade=m.u32(interval);
            const auto voice=voice_for(m,index);
            m.put16(t+0xa0,0);
            f.call(end_voice,voice,0,fade);
        } else {
            f.call(start_voice,t,index);
        }
    }
    const auto tuning=m.u32(bank+40);
    cpu.r6=extend(tuning);
    const auto invert=m.u8(t+0xba);
    const auto transpose=m.u8(t+0xb9);
    const auto offset=int8_t(transpose*(1-invert));
    const auto pitch=float(note)+m.f32(tuning+4*sample);
    m.putf(t+0x2c,pitch);
    cpu.f0.fl=pitch+float(offset);
    m.putf(t+0x2c,cpu.f0.fl);
    apply_mix(f,t,index,true);
}

void advance_stream(Frame& f,Track track,int index) {
    auto& c=f.cpu;
    const auto m=f.mem;
    const auto t=track.base;
    auto stream=track.stream();
    while (stream) {
        const auto code=m.u8(stream);
        if (code<0x80) break;
        const auto command=m.u32(opcode_table+4*(code&0x7f));
        stream=f.call(command,t,stream+1);
    }
    track.stream(stream);
    if (!stream) {
        const auto active=m.u8(t+0xc9);
        c.r2=active;
        if (active) {
            m.put8(t+0xc9,0);
            const auto fade=m.u32(interval);
            f.call(end_voice,voice_for(m,index),0,fade);
            f.call(release_voice,voice_for(m,index));
        }
        return;
    }
    c.f0.fl=m.f32(t+0x50);
    const auto start=track.stream();
    m.putf(t+0x4c,c.f0.fl);
    auto note=m.u8(start);
    read_velocity(track,start,false,note==0x60);
    read_duration(track,false);
    const auto previous=m.u32(t+0x3c);
    const auto position=m.u32(t+0x3c);
    const auto value=m.u8(t+0xcf);
    const auto song=track.song();
    c.r5=extend(song);
    m.put32(t+0x40,previous);
    const auto length=m.u16(t+0x9a);
    m.put16(t+0xaa,0);
    m.put8(t+0xd1,0);
    m.put8(t+0xd0,value);
    const auto end=position+(length<<8);
    c.r3=extend(end);
    m.put32(t+0x3c,end);

    if (song && !m.u32(t+0x84)) {
        const auto patch=m.u16(t+0xae);
        c.r3=m.u16(m.u32(song+32)+2*patch);
        if (c.r3==0xffff) note=0x60;
    }
    if (note==0x60) {
        c.r2=4;
        if (m.u8(t+0xc3)<4) {
            const auto time=m.u32(t+12);
            const auto level=m.u8(t+0xc4);
            m.put8(t+0xc3,4);
            m.put8(t+0xc5,1);
            m.put32(t+0x54,time);
            m.put8(t+0xcd,level);
            c.r2=1; c.r3=extend(time);
        }
    } else {
        sound_note(f,track,index,note);
    }
}

bool process_due_events(Frame& f,Track track,int index) {
    const auto t=track.base;
    const auto m=f.mem;
    if (m.u32(t+8)) f.call(start_voice,t,index);
    const auto step=m.u16(t+0x9c);
    const auto time=m.u32(t+12);
    const auto duration=m.u16(t+0x9a);
    const auto current=time+step;
    f.cpu.r3=extend(current);
    m.put32(t+12,current);
    if (duration==0x7fff) return true;
    auto due=int32_t(m.u32(t+0x3c)-current)<0;
    while (due) {
        if (!track.stream()) return false;
        f.live(t+0xaa,t,index,index*28,-1);
        f.call(read_note,t,index);
        const auto next=m.u32(t+0x3c);
        const auto now=m.u32(t+12);
        f.cpu.r3=extend(now);
        due=int32_t(next-now)<0;
    }
    return track.stream()!=0;
}

void tick_track(Frame& f,Track track,int index) {
    const auto t=track.base;
    const auto m=f.mem;
    auto& c=f.cpu;
    if (!track.stream() || (track.flags()&1) || !process_due_events(f,track,index)) return;
    auto due=[&](unsigned offset) {
        const auto deadline=m.u32(t+offset);
        const auto now=m.u32(t+12);
        c.r3=extend(now);
        return int32_t(deadline-now)<0;
    };
    if (m.u32(t+0x38) && due(20)) f.call(update_pan,t);
    if (m.u32(t+0x34) && due(24)) f.call(update_volume,t);
    const auto left=m.u32(t+16);
    if (left!=~0u) m.put32(t+16,left-1);
    const bool active=left || m.u8(t+0xc9);
    if (!left) {
        for (unsigned offset : {0x38,0x34,0x74,0x78,0x44,8,4}) m.put32(t+offset,0);
        if (active) {
            m.put8(t+0xc9,0);
            f.call(release_voice,voice_for(m,index));
        }
    }
    // Recheck the active flag after releasing a live voice.
    if (active && m.u8(t+0xc9)) {
        if (m.u8(t+0xc3)) f.call(revision(0x8006B508,0x8006B558),t);
        if (m.u8(t+0xd4) && due(0x94)) f.call(revision(0x8006B700,0x8006B750),t);
        const auto vibrato=m.u8(t+0xd5);
        float pitch=m.f32(t+0x30);
        if (vibrato) {
            f.call(revision(0x8006B810,0x8006B860),t);
            pitch+=c.f0.fl;
        }
        if (m.u8(t+0xce)) {
            f.call(revision(0x8006B7B8,0x8006B808),t);
            pitch+=c.f0.fl;
        }
        if (!m.u32(t+8)) {
            f.call(revision(0x8006B39C,0x8006B3EC),t,index,std::bit_cast<uint32_t>(pitch));
            f.call(revision(0x8006B248,0x8006B298),t,index);
            apply_mix(f,t,index,false);
        }
    }
    const auto time=m.u32(t+12), start=m.u32(t+0x40);
    c.r3=extend(start);
    m.put16(t+0xaa,uint16_t((time-start)>>8));
}
} // namespace

void music_tick(uint8_t* ram,recomp_context* ctx) {
    Memory m{ram,__func__};
    auto first=m.u32(queue_head);
    auto end=m.u32(queue_tail);
    Frame f{ram,ctx,__func__,48,16,5};
    scooby_memory_write(ram,extend(f.sp+40),8,ctx->f20.u64,__func__);
    ctx->r3=extend(first);
    while (first!=end) {
        const auto slot=m.u32(queue_head);
        f.call(revision(0x8006A834,0x8006A884),m.u32(commands)+slot*8);
        const auto next=m.u32(queue_head)+1;
        const auto limit=m.u32(capacity);
        m.put32(queue_head,next);
        if (next==limit) m.put32(queue_head,0);
        first=m.u32(queue_head);
        end=m.u32(queue_tail);
        ctx->r3=extend(first);
    }
    auto count=m.s32(track_count);
    Track track{m,m.u32(tracks)};
    for (int i=0;i<count;++i,track.advance()) {
        tick_track(f,track,i-int(control_tracks));
        count=m.s32(track_count);
    }
    ctx->r2=extend(m.u32(interval));
    const auto high=m.u32(f.sp+40);
    ctx->f20.u64=(uint64_t(high)<<32)|m.u32(f.sp+44);
}

void music_read_note(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,40,16,5};
    advance_stream(f,{f.mem,uint32_t(ctx->r4)},int32_t(ctx->r5));
}
} // namespace recovered
