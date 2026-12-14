#pragma once

#include "../../game/frame_events.hpp"
#include "scooby/enhancements.hpp"

#ifdef CAPER_HAS_DLSSG
#include "streamline.hpp"
#include "capture.hpp"
#include <windows.h>
#include <cstdio>
#endif

namespace caper {

// The optional native graphics integration starts before the first Vulkan
// call and outlives the window and all presentation threads.
class FrameSession {
    using State = scooby::frontend::FrameGeneration;
    using Settings = scooby::frontend::Settings;
#ifdef CAPER_HAS_DLSSG
    State capability = State::unavailable;
    bool suspended = true;
    bool attempted = false;

    static State probe() noexcept try {
        HMODULE image = nullptr;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                reinterpret_cast<LPCWSTR>(&probe), &image)) return State::unavailable;
        std::wstring path(32768, L'\0');
        const DWORD size = GetModuleFileNameW(image, path.data(), DWORD(path.size()));
        if (!size || size >= path.size()) return State::unavailable;
        path.resize(size);
        return scooby::frontend::probe_frame_generation(std::filesystem::path(path).parent_path());
    } catch (...) {
        return State::unavailable;
    }

    void update_status() const noexcept {
        using namespace scooby::frontend;
        using dlssg::Status;
        if (capability != State::available) {
            frame_generation = capability;
            return;
        }
        switch (dlssg::status()) {
        case Status::HardwareSchedulingOff: frame_generation = State::scheduling_off; break;
        case Status::MissingRuntime: frame_generation = State::missing_runtime; break;
        case Status::RestartRequired: frame_generation = State::restart; break;
        case Status::UntrustedRuntime:
        case Status::UnsupportedDriver:
        case Status::UnsupportedDevice:
        case Status::UnsupportedDisplay:
        case Status::RuntimeError: frame_generation = State::unavailable; break;
        default: frame_generation = enabled() ? State::ready : State::available; break;
        }
    }
#endif

public:
    FrameSession(const Settings& settings, bool fallback) {
#ifdef CAPER_HAS_DLSSG
        capability = fallback ? State::unavailable : probe();
        attempted = capability == State::available && settings.refresh == scooby::frontend::dlss_frame_generation;
        if (!attempted && !fallback && settings.refresh == scooby::frontend::dlss_frame_generation) {
            const auto* reason = capability == State::scheduling_off ? "Windows GPU scheduling is off" :
                                 capability == State::missing_runtime ? "missing NVIDIA runtime" :
                                 "no supported adapter";
            std::fprintf(stderr, "DLSS Frame Generation unavailable (%s)\n", reason);
        }
        dlssg::configure(attempted);
        update_status();
#endif
    }
    ~FrameSession() {
#ifdef CAPER_HAS_DLSSG
        dlssg::shutdown();
#endif
    }
    bool attempted_start() const noexcept {
#ifdef CAPER_HAS_DLSSG
        return attempted;
#else
        return false;
#endif
    }
    bool enabled() const noexcept {
#ifdef CAPER_HAS_DLSSG
        return capability == State::available && dlssg::requested() && dlssg::supported();
#else
        return false;
#endif
    }
    void ready() const noexcept {
#ifdef CAPER_HAS_DLSSG
        // The first room tick unpauses generation. Startup and static menus
        // have no paired simulation and scene inputs.
        if (enabled()) dlssg::suspend(true);
        update_status();
        if (attempted && !enabled())
            std::fprintf(stderr, "DLSS Frame Generation unavailable (%s)\n", dlssg::reason());
#endif
    }
    void change(const Settings& settings) noexcept {
#ifdef CAPER_HAS_DLSSG
        pause();
        if (capability == State::available)
            dlssg::request(settings.refresh == scooby::frontend::dlss_frame_generation);
        update_status();
#endif
    }
    void pause() noexcept {
#ifdef CAPER_HAS_DLSSG
        if (!suspended) {
            suspended = true;
            dlssg::suspend(true);
            dlssg::discard_scene();
        }
        update_status();
#endif
    }
#ifdef CAPER_HAS_DLSSG
    void event(timing::Event kind, uint32_t list) noexcept {
        if (!enabled()) return;
        switch (kind) {
        case timing::Event::begin:
            if (suspended) {
                dlssg::suspend(false);
                suspended = false;
            }
            dlssg::simulation_begin();
            break;
        case timing::Event::submit:
            if (!suspended) dlssg::simulation_record(list);
            break;
        case timing::Event::suspend:
            pause();
            break;
        }
    }
    bool recording() const noexcept { return !suspended && enabled(); }
#else
    bool recording() const noexcept { return false; }
#endif
};
} // namespace caper
