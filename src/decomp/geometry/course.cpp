#include "chase.h"

namespace recovered {
using namespace chase;
namespace {

constexpr auto resources = global(0x800C0D88);
constexpr auto mesh = global(0x800B2F70);
constexpr auto splines = global(0x80095564);
constexpr auto primary_course = global(0x80089C30);
constexpr auto alternate_course = global(0x80089D58);
constexpr auto chase_group = global(0x800BBB18);
constexpr auto find_mark = revision(0x800669CC, 0x80066A1C);
constexpr auto find_model = revision(0x8005FF48, 0x8005FF98);
constexpr auto find_clip = revision(0x80060218, 0x80060268);
constexpr auto create_object = revision(0x8005AF7C, 0x8005AFCC);
constexpr auto bind_model = revision(0x80060590, 0x800605E0);
constexpr auto init_path = revision(0x80067418, 0x80067468);
constexpr auto floor_at = revision(0x80066810, 0x80066860);
constexpr auto ready_object = revision(0x8005BC00, 0x8005BC50);

struct CourseLoader : Scene {
    uint32_t stack;

    uint32_t mark(unsigned offset) const {
        const uint32_t name = mem.u32(course) + offset;
        call(find_mark, mem.u32(mesh), name);
        return cpu.r2;
    }

    uint32_t model(unsigned offset) const {
        const uint32_t name = mem.u32(course) + offset;
        call(find_model, mem.u32(resources), name);
        return cpu.r2;
    }

    uint32_t spawn(uint32_t model, uint32_t type, uint32_t update, uint32_t collision,
                   uint32_t cleanup) const {
        mem.put32(stack + 16, cleanup);
        mem.put32(stack + 20, 0);
        mem.put32(stack + 24, 88 + 4 * mem.u32(model));
        call(create_object, chase_group, type, update, collision);
        return cpu.r2;
    }

    bool attach(Actor actor, uint32_t model, unsigned offset, uint32_t parent) const {
        const auto bank = mem.u32(resources);
        mem.put32(stack + 16, parent);
        call(bind_model, bank, actor.base, model, actor.base + offset);
        return cpu.r2 != 0;
    }

    bool animation(Actor actor, unsigned offset, unsigned slot) const {
        const auto name = mem.u32(course) + offset;
        call(find_clip, mem.u32(resources), name);
        mem.put32(actor.base + slot, cpu.r2);
        return cpu.r2 != 0;
    }

    void path(uint32_t cursor, float speed, unsigned offset, bool reverse) const {
        const auto definition = mem.u32(course);
        cpu.r3 = extend(definition);
        const auto list = mem.u32(splines);
        cpu.f0.fl = speed;
        mem.put32(stack + 16, 1);
        mem.put32(stack + 20, reverse);
        mem.putf(stack + 24, speed);
        mem.put32(stack + 28, 0);
        mem.put32(stack + 32, !reverse);
        const auto index = mem.u32(definition + offset);
        call(init_path, cursor, list, index, mem.u32(definition + offset + 8));
    }

    void show(Actor actor, unsigned clip) const {
        mem.put32(stack + 16, 0);
        call(animate, actor.base, actor.base + 252, mem.u32(actor.base + clip), 0);
        call(ready_object, actor.base);
    }
};

struct Color {
    uint8_t r,g,b;
    void write(Memory mem, uint32_t at) const {
        mem.put8(at, r);
        mem.put8(at + 1, g);
        mem.put8(at + 2, b);
        mem.put8(at + 3, 0);
    }
    void scatter(Memory mem, uint32_t red, uint32_t green, uint32_t blue) const {
        mem.put8(global(red), r);
        mem.put8(global(green), g);
        mem.put8(global(blue), b);
    }
};

void camera_environment(Scene scene, uint32_t source) {
    auto [mem, cpu] = scene;
    constexpr auto preset = global(0x800955F8);
    constexpr auto lights = global(0x800849D0);
    for (unsigned block = 0; block < 108; block += 16) {
        uint32_t words[4];
        const unsigned count = block == 96 ? 3 : 4;
        for (unsigned i = 0; i < count; ++i)
            words[i] = mem.u32(source + block + 4*i);
        for (unsigned i = 0; i < count; ++i)
            mem.put32(preset + block + 4*i, words[i]);
    }
    auto color = [&](unsigned offset) {
        return Color{mem.u8(preset + offset), mem.u8(preset + offset + 1), mem.u8(preset + offset + 2)};
    };
    const auto sky = color(72);
    const auto start = mem.u32(preset + 64), end = mem.u32(preset + 68);
    const auto fog = color(76);
    const auto ambient = color(80);
    const Color diffuse[] = {color(84), color(88), color(92)};
    const Color direction[] = {color(96), color(100), color(104)};

    sky.scatter(mem, 0x800B328C, 0x800C02C0, 0x800B329C);
    mem.put32(global(0x800BB000), start);
    mem.put32(global(0x800B2FD0), end);
    fog.scatter(mem, 0x800C15D0, 0x800BAFEC, 0x800BB0B1);
    // N64 lighting duplicates each RGB triplet, followed by the light direction.
    ambient.write(mem, lights);
    ambient.write(mem, lights + 4);
    for (unsigned i = 0; i < 3; ++i) {
        const auto slot = lights + 8 + i*16;
        diffuse[i].write(mem, slot);
        diffuse[i].write(mem, slot + 4);
        direction[i].write(mem, slot + 8);
    }
    mem.put32(global(0x800C02C8), camera_pose);
    cpu.r3 = diffuse[2].b;
}

} // namespace

void spawn_pursuer(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 64, 40, 4};
    CourseLoader loader{{mem, *ctx}, frame.base};
    // Failed lookups before allocation propagate the caller's saved object slot.
    uint32_t result = ctx->r16;
    const auto setup = [&] {
        const auto mark = loader.mark(172);
        if (!mark) return;
        const auto model = loader.model(192);
        if (!model) return;
        result = loader.spawn(model, 16, 0x80052800, 0x80052320, 0);
        const Actor actor{result};
        if (!result || !loader.attach(actor, model, 252, 0)) return;
        if (!loader.animation(actor, 212, 188) || !loader.animation(actor, 232, 196) ||
            !loader.animation(actor, 252, 192)) return;
        loader.path(global(0x800955C8), 80.0f, 280, true);
        store(mem, actor.position(), integer_vector(mem, mark + 40));
        const auto rotation = integer_vector(mem, mark + 16);
        ctx->r3 = extend(rotation.y);
        store(mem, result + 36, rotation);
        loader.call(floor_at, mem.u32(mesh), actor.position());
        mem.put32(result + 172, ctx->r2);
        if (!ctx->r2) return;
        const auto floor = mem.u32(result + 172);
        ctx->r3 = extend(mem.u32(course));
        mem.put32(result + 208, 0);
        mem.put32(result + 212, mem.u32(floor + 112));
        if (uint32_t(ctx->r3) == primary_course) {
            for (unsigned part : {360u, 364u})
                loader.call(revision(0x8005B32C,0x8005B37C), mem.u32(result + part), 0);
        }
        loader.show(actor, 188);
        loader.call(0x800524CC, result, actor.state(), 1);
    };
    setup();
    ctx->r2 = extend(result);
}

void stop_rider_sound(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 24, 16, 0};
    if (const auto emitter = mem.u32(ctx->r4 + 244)) Scene{mem,*ctx}.call(0x80039B3C, emitter);
}

void spawn_rider(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 96, 72, 4};
    CourseLoader loader{{mem, *ctx}, frame.base};
    uint32_t result = ctx->r17;
    const auto setup = [&] {
        const auto mark = loader.mark(52);
        if (!mark) return;
        const auto model = loader.model(72);
        if (!model) return;
        result = loader.spawn(model, 17, 0x80052138, 0x80051860, 0x80052EB0);
        if (!result) return;
        const Actor actor{result};
        loader.call(find_model, mem.u32(resources), global(0x80093D40));
        if (!loader.attach(actor, ctx->r2, 248, 0)) return;
        if (!loader.attach(actor, model, 252, mem.u32(result + 248))) return;
        if (!loader.animation(actor, 92, 228)) return;
        loader.animation(actor, 112, 232);  // Turning poses are optional.
        if (!loader.animation(actor, 132, 240) || !loader.animation(actor, 152, 236)) return;
        const auto idle = mem.u32(result + 228);
        for (unsigned slot : {164, 184, 220, 188, 192, 164, 200, 168, 172, 176, 208, 212})
            mem.put32(result + slot, 0);
        mem.put32(result + 224, idle);

        constexpr auto cursor = global(0x80095598);
        loader.path(cursor, 20.0f, 284, false);
        const auto point = frame.base + 56, angles = frame.base + 40;
        loader.call(sample_path, cursor, point, angles);
        const auto heading = (mem.u32(angles + 4) & 0xfff) + unit;
        mem.put32(result + 204, heading);
        mem.put32(result + 40, heading);
        mem.put32(result + 12, truncate_word(mem.f32(point)));
        mem.put32(result + 16, mem.u32(mark + 44));
        ctx->f0.fl = mem.f32(point + 8);
        const auto settings = mem.u32(course);
        mem.put32(result + 244, 0);
        mem.put32(result + 20, truncate_word(ctx->f0.fl));
        if (auto cue = mem.u32(settings)) {
            loader.call(0x80039438, result, cue);
            mem.put32(result + 244, ctx->r2);
        }
        loader.call(floor_at, mem.u32(mesh), actor.position());
        mem.put32(result + 216, ctx->r2);
        if (ctx->r2) mem.put32(result + 180, mem.u32(ctx->r2 + 112));
        loader.show(actor, 228);
    };
    setup();
    ctx->r2 = extend(result);
}

void configure_chase_camera(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 56, 40, 2};
    Scene scene{mem, *ctx};
    const auto name = mem.u32(course) + 32;
    scene.call(revision(0x80066938,0x80066988), mem.u32(global(0x800B7960)), name);
    const uint32_t record = ctx->r2;
    if (!record) return;
    const auto list = mem.u32(splines);
    ctx->f0.fl = 110.0f;
    mem.put32(frame.base + 16, 1);
    mem.put32(frame.base + 20, 0);
    mem.put32(frame.base + 28, 0);
    mem.put32(frame.base + 32, 0);
    mem.putf(frame.base + 24, ctx->f0.fl);
    scene.call(init_path, camera_path, list, 3, 0);
    camera_environment(scene, record);
    ctx->r2 = 1;
}

void start_chase_course(uint8_t* ram, recomp_context* ctx) {
    Memory mem{ram, __func__};
    SavedFrame frame{mem, *ctx, 32, 16, 2};
    Scene scene{mem, *ctx};
    const uint32_t mode = ctx->r5;
    mem.put32(course, (mode & 0x7f) ? alternate_course : primary_course);
    const auto definition = mem.u32(course);
    const auto bank = mem.u32(global(0x800C06BC));
    mem.put32(course_finished, 0);
    scene.call(0x80042608, bank, definition + 12);
    mem.put32(splines, ctx->r2);
    if (!ctx->r2) return;
    scene.call(0x800531A4);
    if (!ctx->r2) return;
    scene.call(0x80052ED8);
    mem.put32(rider, ctx->r2);
    if (!ctx->r2) return;
    mem.put32(pursuer, 0);
    if (!(mode & 0x80)) {
        scene.call(0x80052C6C);
        mem.put32(pursuer, ctx->r2);
    }
    mem.put32(global(0x800BB014), 4);
    ctx->r2 = 1;
}

} // namespace recovered
