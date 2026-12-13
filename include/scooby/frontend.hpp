#pragma once
#include "preferences.hpp"
#include <cstdlib>
#include <memory>

namespace scooby::frontend {
// The game owns the presentation window, input and settings while it runs.
// Only telemetry and explicit pause/stop requests cross the process boundary.
inline constexpr uint32_t channel_magic = 0x43465032;
#ifndef _WIN32
using LONG = int32_t;
#endif
struct Shared {
    uint32_t magic=channel_magic, bytes=sizeof(Shared), service_pid=0;
    uint64_t service_start=0;
    volatile LONG stop=0, pause=0, paused=0, settings_serial=0, applied_serial=0;
    volatile LONG first_frame=0, tasks=0, presents=0, heartbeat=0, controller_polls=0, audio_errors=0;
    volatile LONG render_scale_x100=100, gamepad_connected=0, last_buttons=0, last_stick_x=0, last_stick_y=0;
    volatile LONG pak_writes=0, pause_count=0;
};
#ifdef _WIN32
// Own the value across subsequent environment reads, including Unicode paths.
inline std::wstring environment_value(const wchar_t* key) {
    wchar_t* raw = nullptr;
    size_t length = 0;
    if (_wdupenv_s(&raw, &length, key) != 0)
        throw std::runtime_error("Could not read the game environment");
    std::unique_ptr<wchar_t, decltype(&std::free)> value(raw, std::free);
    return value ? value.get() : L"";
}
inline LONG read(volatile LONG& value) { return InterlockedCompareExchange(&value,0,0); }
inline void write(volatile LONG& value,LONG n) { InterlockedExchange(&value,n); }
inline LONG increment(volatile LONG& value) { return InterlockedIncrement(&value); }
#else
inline LONG read(volatile LONG& value) { return __atomic_load_n(&value,__ATOMIC_ACQUIRE); }
inline void write(volatile LONG& value,LONG n) { __atomic_store_n(&value,n,__ATOMIC_RELEASE); }
inline LONG increment(volatile LONG& value) { return __atomic_add_fetch(&value,1,__ATOMIC_ACQ_REL); }
#endif

class Channel {
    Shared local_{};
    Shared* shared_=&local_;
    launcher::Preferences prefs_{};
    std::filesystem::path file_;
    bool initialized_=false;
#ifdef _WIN32
    HANDLE mapping_=nullptr;
    void map(bool fresh) {
        shared_=static_cast<Shared*>(MapViewOfFile(mapping_,FILE_MAP_ALL_ACCESS,0,0,sizeof(Shared)));
        if(!shared_) throw std::runtime_error("Cannot map game session");
        if(fresh) *shared_=Shared{};
        if(shared_->magic!=channel_magic || shared_->bytes!=sizeof(Shared))
            throw std::runtime_error("Game session version differs");
        initialized_=true;
    }
    static uint64_t started(HANDLE process) {
        FILETIME creation{},exit{},kernel{},user{};
        if(!GetProcessTimes(process,&creation,&exit,&kernel,&user))return 0;
        return (uint64_t(creation.dwHighDateTime)<<32)|creation.dwLowDateTime;
    }
#endif
public:
    Channel()=default;
    Channel(const Channel&)=delete;
    Channel& operator=(const Channel&)=delete;
#ifdef _WIN32
    ~Channel() {
        if(shared_ && shared_!=&local_) UnmapViewOfFile(shared_);
        if(mapping_) CloseHandle(mapping_);
    }
    // The service inherits a handle before it starts. Closing the launcher
    // during startup cannot destroy the session or terminate the game.
    void create(const std::wstring& name) {
        SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
        mapping_=CreateFileMappingW(INVALID_HANDLE_VALUE,&sa,PAGE_READWRITE,0,sizeof(Shared),name.c_str());
        if(!mapping_ || GetLastError()==ERROR_ALREADY_EXISTS) throw std::runtime_error("A game session already exists");
        map(true);
    }
    bool bind(HANDLE service) {
        shared_->service_start=started(service);
        shared_->service_pid=GetProcessId(service);
        return shared_->service_start && shared_->service_pid;
    }
    bool open(const std::wstring& name) {
        mapping_=OpenFileMappingW(FILE_MAP_ALL_ACCESS,FALSE,name.c_str());
        if(!mapping_) {
            if(GetLastError()==ERROR_FILE_NOT_FOUND) return false;
            throw std::runtime_error("Cannot open game session");
        }
        map(false);
        return true;
    }
    HANDLE reconnect() const {
        // A reused PID must never turn an unrelated process into a session.
        HANDLE service=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,shared_->service_pid);
        if(!service || !shared_->service_start || started(service)!=shared_->service_start) {
            if(service) CloseHandle(service);
            throw std::runtime_error("Cannot reconnect to the active game service");
        }
        return service;
    }
#endif
    explicit operator bool() const { return initialized_; }
    Shared* operator->() const { return shared_; }
    bool open_environment() {
#ifdef _WIN32
        if(auto name=environment_value(L"CAPER64_LAUNCHER_CHANNEL"); !name.empty() && !open(name))
            throw std::runtime_error("Game session unavailable");
        const auto directory=environment_value(L"CAPER64_DATA");
        const auto* data=directory.c_str();
#else
        const auto* data=std::getenv("CAPER64_DATA");
#endif
        if(data && *data) {
            file_=std::filesystem::path(data)/"settings.json";
            if(std::filesystem::exists(file_)) prefs_=launcher::deserialize(launcher::read_json(file_));
        }
        initialized_=true;
        return true;
    }
    Settings snapshot() const { return prefs_.game; }
    const launcher::Preferences& preferences() const { return prefs_; }
    void configure(const launcher::Preferences& value) {
        const auto json=launcher::serialize(value);
        auto checked=launcher::deserialize(json);
        if(!file_.empty()) launcher::atomic_json(file_,json);
        prefs_=std::move(checked);
        increment(shared_->settings_serial);
    }
};
} // namespace scooby::frontend
