#pragma once
#include "display.h"

namespace recovered::chase {
using namespace geometry;

// Both versions store the course settings, camera and rider next to one another.
// The two actors share the base object layout but use different extension data.
constexpr auto course = global(0x80095560);
constexpr auto camera_path = global(0x80095568);
constexpr auto camera_eye = global(0x80095608);
constexpr auto camera_target = camera_eye + 12;
constexpr auto camera_up = camera_eye + 24;
constexpr auto clip_planes = global(0x8009562C);
constexpr auto rider = global(0x80095664);
constexpr auto pursuer = global(0x80095668);
constexpr auto camera_pose = global(0x80095670);
constexpr auto fade_frames = global(0x800B2E44);
constexpr auto course_finished = global(0x800B594C);
constexpr auto controls = global(0x800BFB50);
constexpr auto game_view = global(0x800BB7F0);

constexpr auto sound = 0x80039E98;
constexpr auto adjust_counter = 0x80049494;
constexpr auto remove_object = revision(0x8005B10C, 0x8005B15C);
constexpr auto contact_points = revision(0x8005E218, 0x8005E268);
constexpr auto impact = revision(0x8005ED0C, 0x8005ED5C);
constexpr auto animate = revision(0x8005F054, 0x8005F0A4);
constexpr auto make_rotation = revision(0x80058A20, 0x80058A70);
constexpr auto rotate_vector = revision(0x800577F0, 0x80057840);
constexpr auto rotate_wide = revision(0x80057930, 0x80057980);
constexpr auto sample_path = revision(0x80067008, 0x80067058);
constexpr auto advance_path = revision(0x80067240, 0x80067290);
constexpr auto set_speed = revision(0x80066FAC, 0x80066FFC);
constexpr auto move_on_mesh = revision(0x8006580C, 0x8006585C);
constexpr auto distance = revision(0x80056D5C, 0x80056DAC);

struct Actor {
    uint32_t base;
    uint32_t position() const { return base + 12; }
    uint32_t velocity() const { return base + 24; }
    uint32_t state() const { return base + 164; }
};

struct Scene : Calls {
    Scene(Memory memory, recomp_context& context) : Calls{memory, context} {}

    void fade(uint32_t slot, uint32_t next) const {
        constexpr int frames = 12;
        constexpr int step = (255 << 16) / frames;
        mem.put32(fade_frames, frames);
        for (auto channel : {0x800BAFE0u, 0x800C0BA2u, 0x800BB16Cu, 0x800BFB68u})
            mem.put8(global(channel), 0);
        mem.put32(global(0x800B2FC4), 0);
        mem.put32(slot, next);
        mem.put32(global(0x800BB098), step);
        cpu.r2 = next;
        cpu.r3 = step;
    }

    void cue(uint32_t offset) const {
        uint32_t index = cpu.r5;
        cpu.r2 = index & 0x8000;
        if (cpu.r2) {
            // The high flag makes the index relative to this actor's sound bank.
            cpu.r2 = index & 0x7fff;
            index = mem.u32(cpu.r4 + offset) + uint32_t(cpu.r2);
        }
        cpu.r3 = extend(index);
        call(sound, cpu.r4, uint16_t(index), 0, unit);
    }

    void yaw(uint32_t matrix, uint32_t angles, int32_t heading) const {
        store(mem, angles, Vec3i{0, heading, 0});
        call(make_rotation, angles, matrix);
    }

    bool touches(uint32_t other, uint32_t actor, uint32_t first) const {
        call(contact_points, other, actor, first, first + 16);
        return cpu.r2 != 0;
    }
    bool deflect(Actor actor, uint32_t first, uint32_t relative) const {
        store(mem, relative, Vec3i{});
        mem.put32(cpu.r29 + 16, 0xffff);
        call(impact, first + 16, actor.velocity(), first, relative);
        return cpu.r2 != 0;
    }
};

} // namespace recovered::chase
