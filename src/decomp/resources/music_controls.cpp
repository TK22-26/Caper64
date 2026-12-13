#include "music.hpp"
#include <algorithm>
#include <bit>

namespace recovered {
using namespace music;
namespace {
void stop_track(Track track,uint32_t frames) {
    if (track.flags()&1) {
        track.m.put32(track.base+28,1);
        track.m.put32(track.base+16,0);
        track.m.put32(track.base,track.flags()&~1u);
    } else {
        track.m.put32(track.base+28,frames ? frames : 1);
        track.m.put32(track.base+16,frames);
    }
}

template<typename Action>
void modify_tracks(Memory m,recomp_context* ctx,unsigned cursor,bool reload_count,Action change) {
    const auto id=uint32_t(ctx->r4);
    ctx->r2=0;
    if (!id) return;
    auto count=m.s32(track_count);
    Track track{m,m.u32(tracks)};
    for (int i=0;i<count;++i) {
        if (track.handle()==id) {
            change(track);
            ++ctx->r2;
        }
        track.advance();
        if (reload_count) count=m.s32(track_count);
    }
    ctx->r3=extend(track.base+(count>0 ? cursor : 0));
}

Address take_effect_bank(Memory m) {
    auto bank=m.u32(next_effects);
    if (bank) m.put32(next_effects,0);
    else bank=m.u32(effects);
    if (bank && !m.u32(next_bank)) m.put32(next_bank,m.u32(bank+16));
    return bank;
}

} // namespace

void music_set_master_volume(uint8_t* ram,recomp_context* ctx) {
    Memory m{ram,__func__};
    if (ctx->r4&1) m.put16(master_volume,uint16_t(ctx->r5));
    if (ctx->r4&2) m.put16(master_volume+2,uint16_t(ctx->r5));
    ctx->r2=ctx->r4&2;
}

void music_start_song(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,24,16,1};
    const auto id=f.call(song_start);
    f.call(resume,id);
    ctx->r2=extend(id);
}

void music_start_effect(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,24,0};
    const auto bank=take_effect_bank(f.mem);
    if (bank) {
        f.mem.put32(f.sp+16,~0u);
        f.call(effect_start,bank,ctx->r4,128,128);
    } else ctx->r2=0;
    f.mem.put32(next_bank,0);
}

void music_start_effect_ex(uint8_t* ram,recomp_context* ctx) {
    Frame f{ram,ctx,__func__,32,24,0};
    const auto number=uint32_t(ctx->r4), volume=uint32_t(ctx->r5), pan=uint32_t(ctx->r6);
    const bool reuse=ctx->r7!=0;
    auto priority=f.mem.u32(f.sp+48);
    const auto bank=take_effect_bank(f.mem);
    ctx->r2=0;
    if (bank && reuse) {
        int32_t count=f.mem.s32(track_count);
        Track track{f.mem,f.mem.u32(voiced_tracks)};
        for (int i=4;i<count;++i) {
            ctx->r3=extend(track.base+0x78);
            if (f.mem.u16(track.base+0xa6)==number && track.bank()==bank) {
                if (priority==~0u) priority=f.mem.u32(bank+28+8*number);
                f.mem.put32(f.sp+16,pan);
                f.mem.put32(f.sp+20,priority);
                f.call(revision(0x8006C148,0x8006C198),track.base,bank,number,volume);
                f.mem.put32(next_bank,0);
                return;
            }
            count=f.mem.s32(track_count);
            track.advance();
            ctx->r3=extend(track.base+0x78);
        }
    }
    if (bank) {
        f.mem.put32(f.sp+16,priority);
        f.call(effect_start,bank,number,volume,pan);
    }
    f.mem.put32(next_bank,0);
}

void music_stop_group(uint8_t* ram,recomp_context* ctx) {
    Memory m{ram,__func__};
    const auto count=m.s32(track_count);
    Track t{m,m.u32(tracks)};
    ctx->r2=extend(count);
    if (count<=0) return;
    for (int i=0;i<count;++i,t.advance()) {
        const auto mask=t.bank() ? 1u : 2u;
        if ((ctx->r4&mask) && t.stream() && m.s32(t.base+16)==-1)
            stop_track(t,uint32_t(ctx->r5));
    }
    ctx->r3=extend(t.base+16);
    ctx->r2=0;
}

void music_count_group(uint8_t* ram,recomp_context* ctx) {
    Memory m{ram,__func__};
    const auto count=m.s32(track_count);
    Track t{m,m.u32(tracks)};
    unsigned playing=0;
    for (int i=0;i<count;++i,t.advance())
        if (t.stream() && (ctx->r4&(t.bank() ? 1u : 2u))) ++playing;
    ctx->r2=playing;
    ctx->r3=extend(count>0 ? t.base+0x78 : uint32_t(count));
}

void music_stop_handle(uint8_t* ram,recomp_context* ctx) {
    Memory m{ram,__func__};
    const auto id=uint32_t(ctx->r4);
    ctx->r2=0;
    if (!id) return;
    const auto count=m.s32(track_count);
    Track t{m,m.u32(tracks)};
    for (int i=0;i<count;++i,t.advance()) {
        if (t.handle()==id && m.s32(t.base+16)==-1) {
            stop_track(t,uint32_t(ctx->r5));
            ++ctx->r2;
        }
    }
    if (count>0) ctx->r3=extend(t.base+16);
}

void music_count_handle(uint8_t* ram,recomp_context* ctx) {
    modify_tracks({ram,__func__},ctx,0,false,[](Track){});
}

void music_set_volume(uint8_t* ram,recomp_context* ctx) {
    modify_tracks({ram,__func__},ctx,0x9e,false,[&](Track t) {
        t.m.put16(t.base+0x9e,uint16_t(ctx->r5));
    });
}

void music_set_pan(uint8_t* ram,recomp_context* ctx) {
    modify_tracks({ram,__func__},ctx,0xbe,true,[&](Track t) {
        t.m.put16(t.base+0xb0,uint16_t(ctx->r5));
        t.m.put8(t.base+0xbe,0xff);
    });
}

void music_set_frequency(uint8_t* ram,recomp_context* ctx) {
    const auto delta=std::bit_cast<float>(uint32_t(ctx->r5));
    modify_tracks({ram,__func__},ctx,0x30,false,[&](Track t) {
        ctx->f0.fl=delta+t.m.f32(t.base+0x90);
        t.m.putf(t.base+0x30,ctx->f0.fl);
    });
}

void music_set_tempo(uint8_t* ram,recomp_context* ctx) {
    const int tempo=std::clamp(int32_t(ctx->r5),1,256);
    modify_tracks({ram,__func__},ctx,0x9c,false,[=](Track t) {
        const auto increment=t.m.u16(t.base+0xa8)*tempo/128;
        t.m.put16(t.base+0x98,uint16_t(tempo));
        t.m.put16(t.base+0x9c,uint16_t(increment));
    });
}
} // namespace recovered
