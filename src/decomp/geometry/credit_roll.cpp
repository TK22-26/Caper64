#include "pak.h"
#include <algorithm>

namespace recovered {
using namespace pak;
namespace {

// The credit roll keeps the original two-frame display queue. Backgrounds
// advance on a separate timer while the text moves at a fixed Q12 rate.
struct Credits : Menu {
    enum class Phase { fade_in, scroll, pause, fade_out, crossfade };
    static constexpr auto current_music = global(0x800B3280);
    static constexpr auto font_data = global(0x80085E88);
    static constexpr auto load = revision(0x8005FBC8,0x8005FC18);
    static constexpr auto unload = revision(0x80060740,0x80060790);
    static constexpr auto receive = revision(0x800766D0,0x80076720);
    static constexpr uint32_t switches[] = {
        global(0x800B328C),global(0x800C02C0),global(0x800B329C)
    };

    uint32_t caption, bounds, tint;
    uint32_t picture = 0, queued = 0, slide_ticks = 0, delay = 20;
    Phase phase = Phase::fade_in;
    bool finished = false;
    float alpha = 0, step = 12.8f;

    uint32_t count() const { return mem.u32(stack+68); }
    uint32_t index() const { return mem.u32(stack+76); }
    uint32_t rate() const { return mem.u32(stack+280); }

    void save_settings() const {
        for (unsigned i=0;i<3;++i) {
            mem.put8(stack+143+8*i,mem.u8(switches[i]));
            mem.put8(switches[i],0);
        }
    }
    void restore_settings() const {
        for (unsigned i=0;i<3;++i) mem.put8(switches[i],mem.u8(stack+143+8*i));
    }

    uint32_t audio_time() const {
        call(revision(0x80077BB0,0x80077C00));
        const auto high = (uint32_t(cpu.r2) << 6) | (uint32_t(cpu.r3) >> 26);
        const auto low = uint32_t(cpu.r3) << 6;
        call(revision(0x8007FF80,0x8007FFE0),high,low,0,3000);
        return cpu.r3;
    }

    void wait_audio() const {
        for (;;) {
            call(0x8003A224);
            if (!cpu.r2) return;
            const auto until = audio_time() + 30000;
            do {
                audio_time();
                cpu.r4 = cpu.r2;
                cpu.r5 = cpu.r3;
            } while (!cpu.r4 && uint32_t(cpu.r5) < until);
        }
    }

    void scroll() {
        if (slide_ticks-- == 0) {
            const auto size = count(), current = index();
            slide_ticks = mem.u32(stack+108);
            if (current < size - 1) {
                const auto next = mem.u32(stack+172)+4;
                const auto group = mem.u32(assets);
                mem.put32(stack+172,next);
                const auto name = mem.u32(next);
                mem.put32(stack+84,picture);
                mem.put32(stack+76,current+1);
                call(load,group,name);
                picture = cpu.r2;
                if (picture) {
                    delay = 20;
                    step = 12.8f;
                    alpha = 0;
                    phase = Phase::crossfade;
                } else picture = mem.u32(stack+84);
            }
        }
        const auto position = mem.u32(stack+116) - rate();
        mem.put32(stack+116,position);
        const auto height = mem.s16(bounds+6);
        const int y = int32_t(position) / unit;
        const auto bottom = mem.u32(stack+124) - height + y;
        mem.put32(stack+132,y);
        if (int32_t(bottom) < 0) {
            phase = Phase::pause;
            delay = 10;
        }
    }

    void set_exit_fade() const {
        constexpr uint32_t duration = 12;
        mem.put32(global(0x800B2E44),duration);
        for (auto flag : {global(0x800BAFE0),global(0x800C0BA2),
                          global(0x800BB16C),global(0x800BFB68)}) mem.put8(flag,0);
        mem.put32(global(0x800B2FC4),255u<<16);
        mem.put32(global(0x800BB098),-(255<<16)/int(duration));
    }

    void advance() {
        switch (phase) {
        case Phase::fade_in:
        case Phase::crossfade: {
            alpha = std::clamp(alpha + step,0.0f,255.0f);
            const bool overlap = phase == Phase::crossfade;
            if (delay-- == 0) {
                alpha = 255;
                phase = Phase::scroll;
                if (overlap) call(unload,mem.u32(assets),mem.u32(stack+84));
            }
            if (overlap) scroll();
            break;
        }
        case Phase::scroll:
            scroll();
            break;
        case Phase::pause:
            if (delay-- == 0) {
                if (!mem.u32(stack+284)) finished = true;
                else {
                    phase = Phase::fade_out;
                    delay = 16;
                    step = -16;
                }
            }
            break;
        case Phase::fade_out:
            alpha = std::clamp(alpha + step,0.0f,255.0f);
            mem.put8(mem.u32(stack+272)+3,uint8_t(alpha));
            if (delay-- == 0) {
                if (mem.u32(stack+284)) set_exit_fade();
                finished = true;
            }
            break;
        }
    }

    void background(bool previous) const {
        const auto w = mem.u16(picture);
        const auto h = mem.u16(picture+4);
        mem.put32(stack+16,1024);
        mem.put32(stack+20,phase == Phase::crossfade || alpha != 255);
        mem.put32(stack+24,0);
        mem.put32(stack+28,0);
        for (unsigned i=0;i<3;++i) mem.put32(stack+32+4*i,mem.u8(tint+i));
        cpu.f0.u32l = uint32_t(previous ? 255-alpha : alpha);
        const auto image = previous ? mem.u32(stack+84) : picture;
        mem.put32(stack+44,uint8_t(cpu.f0.u32l));
        call(revision(0x80061F04,0x80061F54),image,(480-w)/2,(240-h)/2,1024);
    }

    void render() {
        call(revision(0x80060D4C,0x80060D9C),viewport,phase == Phase::fade_out);
        call(revision(0x80062CDC,0x80062D2C),viewport,0,0);
        constexpr auto scene = global(0x800849D0);
        call(revision(0x800633C4,0x80063414),scene,scene+8,mem.u32(global(0x800BB9D8)));
        if (phase == Phase::crossfade) background(true);
        background(false);
        const auto y = mem.u32(stack+132);
        const auto x = mem.s16(bounds);
        const auto color = mem.u32(stack+272);
        const auto content = mem.u32(stack+92);
        mem.put32(stack+16,y);
        const auto width = mem.s16(bounds+4);
        mem.put32(stack+24,bounds);
        mem.put32(stack+20,width);
        for (unsigned i=0;i<4;++i) mem.put32(stack+28+4*i,mem.u8(color+i));
        ++queued;
        call(0x8003EAF8,font_data,content,1,x);
        call(revision(0x80061284,0x800612D4),events);
    }

    void check_skip() {
        const auto left = do_lwl(mem.ram,cpu.r2,0,extend(input));
        const auto word = do_lwr(mem.ram,left,3,extend(input));
        cpu.r3 = extend(mem.s16(input+4));
        do_swl(mem.ram,0,extend(old_input),word);
        do_swr(mem.ram,3,extend(old_input),word);
        mem.put16(old_input+4,cpu.r3);
        call(read_pad,input,old_input);
        if ((mem.u16(input) & 0x1000) && !(mem.u16(old_input) & 0x1000) && phase == Phase::scroll) {
            phase = Phase::pause;
            delay = 10;
            alpha = 255;
        }
    }

    void retrace() {
        const bool poll = mem.u32(stack+100) & 1;
        if (!poll) call(0x8003A224);
        if (!finished) {
            if (poll) check_skip();
            if (int32_t(queued) < 2) {
                advance();
                render();
            }
        }
        mem.put32(stack+100,mem.u32(stack+100)+1);
    }

    void present() {
        const auto message = stack+52;
        do {
            call(receive,events,message,0);
        } while (int32_t(cpu.r2) == -1);
        const auto current = index();
        mem.put32(stack+172,mem.u32(stack+60)+current*4);
        do {
            call(receive,events,message,1);
            switch (mem.s16(mem.u32(message))) {
            case 1: retrace(); break;
            case 2: --queued; break;
            case 3:
                call(revision(0x80069FA8,0x80069FF8),3,0);
                queued += 3;
                finished = true;
                break;
            default: break;
            }
            cpu.r3 = queued != 0;
        } while (!finished || queued);
    }

    void play() {
        call(0x80042608,mem.u32(global(0x800C02CC)),caption);
        mem.put32(stack+92,cpu.r2);
        if (!cpu.r2) return;
        const auto width = mem.s16(bounds+4);
        call(0x8003E76C,font_data,mem.u32(stack+92),width);
        const auto speed = rate();
        mem.put32(stack+124,cpu.r2);
        const auto height = mem.u32(stack+124);
        slide_ticks = (height * (speed >> 12)) / count();
        const auto box_height = mem.s16(bounds+6);
        cpu.r4 = extend(mem.u32(font_data+4));
        cpu.r5 = extend(mem.u32(font_data+8));
        const uint32_t start = mem.s16(bounds+2) + box_height + uint32_t(cpu.r4) + uint32_t(cpu.r5);
        mem.put32(stack+132,start);
        mem.put32(stack+116,start << 12);
        mem.put32(stack+108,slide_ticks);
        present();
    }

    void load_pictures() {
        call(load,mem.u32(assets),global(0x80093DDC));
        mem.put32(font_data+16,cpu.r2);
        if (!cpu.r2) return;
        const auto slot = index();
        const auto table = mem.u32(stack+60);
        cpu.r4 = extend(mem.u32(assets));
        call(load,cpu.r4,mem.u32(table+4*slot));
        picture = cpu.r2;
        if (picture) {
            play();
            call(unload,mem.u32(assets),picture);
        }
    }

    void run() {
        mem.put32(stack+60,cpu.r4);
        mem.put32(stack+68,cpu.r5);
        const auto song = mem.u32(current_music);
        tint = mem.u32(stack+276);
        mem.put32(stack+76,0);
        mem.put32(stack+100,0);
        mem.put32(stack+84,0);
        save_settings();
        call(0x8003A0C4,song,0);
        wait_audio();
        constexpr auto music_range = global(0x80086668);
        const auto end = mem.u32(music_range+4), begin = mem.u32(music_range);
        mem.put32(current_music,0);
        call(revision(0x80068C70,0x80068CC0),begin,end-begin);
        mem.put32(stack+164,cpu.r2);
        if (cpu.r2) {
            call(0x8003A150,mem.u32(stack+164),stack+48);
            load_pictures();
            const auto handle = mem.u32(stack+48);
            call(0x80039FBC,mem.u32(stack+164),handle,0);
            wait_audio();
            call(0x8003A150,mem.u32(global(0x800BFB80)),current_music);
            call(0x8003A224);
        }
        restore_settings();
    }
};
} // namespace

void play_credit_roll(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,256,176,9,216,5};
    Credits roll{{{mem,*ctx},frame.base},uint32_t(ctx->r6),uint32_t(ctx->r7),0};
    roll.run();
}

void show_credits(uint8_t* ram,recomp_context* ctx) {
    Memory mem{ram,__func__};
    SavedFrame frame{mem,*ctx,64,56,1};
    Calls host{mem,*ctx};
    const uint32_t fade = ctx->r4;
    host.call(0x8003D5C4);
    const auto bounds = frame.base+32, shade = frame.base+40, ink = frame.base+48;
    ctx->r3 = 255;
    for (unsigned i=0;i<3;++i) mem.put8(ink+i,224);
    for (unsigned i=0;i<3;++i) mem.put8(shade+i,128);
    mem.put16(bounds,40);
    mem.put16(bounds+4,400);
    mem.put16(bounds+6,240);
    mem.put8(ink+3,255);
    mem.put8(shade+3,255);
    mem.put16(bounds+2,0);
    mem.put32(frame.base+16,ink);
    mem.put32(frame.base+20,shade);
    mem.put32(frame.base+24,unit);
    mem.put32(frame.base+28,fade);
    host.call(0x80053F20,global(0x80089ED0),1,global(0x80093DFC),bounds);
}

} // namespace recovered
