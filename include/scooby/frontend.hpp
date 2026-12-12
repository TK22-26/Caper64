#pragma once
#include "frontend_settings.hpp"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include "preferences.hpp"
#include <cstdlib>
#endif
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace scooby::frontend {
inline constexpr uint32_t channel_magic = 0x53434631;
#ifdef _WIN32
inline constexpr UINT attach_message = WM_APP + 74, command_message = WM_APP + 75;
enum Command { Menu = 1, Fullscreen = 2, Mute = 3 };
#else
using LONG = int32_t;
#endif
struct Shared {
    uint32_t magic=channel_magic, version=1, bytes=sizeof(Shared), owner_pid=0;
    uint64_t parent_window=0;
    Settings settings{}; // Protected by the named mutex, including between processes.
    volatile LONG stop=0, pause=0, capture=0, paused=0, settings_serial=0, applied_serial=0;
    volatile LONG tasks=0, presents=0, heartbeat=0, controller_polls=0, audio_errors=0;
    volatile LONG render_scale_x100=100, gamepad_connected=0, last_buttons=0, last_stick_x=0, last_stick_y=0;
    volatile LONG pak_writes=0, pause_count=0;
};
#ifdef _WIN32
inline LONG read(volatile LONG& value) { return InterlockedCompareExchange(&value,0,0); }
inline void write(volatile LONG& value,LONG n) { InterlockedExchange(&value,n); }
inline LONG increment(volatile LONG& value) { return InterlockedIncrement(&value); }
class Channel {
    HANDLE mapping_=nullptr, mutex_=nullptr, owner_=nullptr;
    Shared* shared_=nullptr;
public:
    Channel()=default;
    Channel(const Channel&)=delete;
    Channel& operator=(const Channel&)=delete;
    ~Channel(){ if(shared_) UnmapViewOfFile(shared_); if(mapping_) CloseHandle(mapping_); if(mutex_) CloseHandle(mutex_); if(owner_) CloseHandle(owner_); }
    explicit operator bool() const { return shared_!=nullptr; }
    Shared* operator->() const { return shared_; }
    bool create(const std::wstring& name, HWND parent) {
        mapping_=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(Shared),name.c_str());
        if(!mapping_ || GetLastError()==ERROR_ALREADY_EXISTS) return false;
        shared_=static_cast<Shared*>(MapViewOfFile(mapping_,FILE_MAP_ALL_ACCESS,0,0,sizeof(Shared)));
        mutex_=CreateMutexW(nullptr,FALSE,(name+L"-settings").c_str());
        if(!shared_ || !mutex_) return false;
        *shared_=Shared{}; shared_->owner_pid=GetCurrentProcessId();
        shared_->parent_window=reinterpret_cast<uint64_t>(parent);
        return true;
    }
    bool open_environment() {
        wchar_t name[256]{}; auto n=GetEnvironmentVariableW(L"SCOOBY_LAUNCHER_CHANNEL",name,256);
        if(!n) return false;
        if(n>=256) throw std::runtime_error("Invalid launcher channel name");
        mapping_=OpenFileMappingW(FILE_MAP_ALL_ACCESS,FALSE,name);
        if(mapping_) shared_=static_cast<Shared*>(MapViewOfFile(mapping_,FILE_MAP_ALL_ACCESS,0,0,sizeof(Shared)));
        mutex_=OpenMutexW(SYNCHRONIZE|MUTEX_MODIFY_STATE,FALSE,(std::wstring(name)+L"-settings").c_str());
        if(!shared_ || !mutex_ || shared_->magic!=channel_magic || shared_->version!=1 || shared_->bytes!=sizeof(Shared))
            throw std::runtime_error("Launcher channel version differs");
        DWORD pid=0; auto parent=reinterpret_cast<HWND>(shared_->parent_window);
        GetWindowThreadProcessId(parent,&pid);
        if(pid!=shared_->owner_pid || !IsWindow(parent)) throw std::runtime_error("Launcher window owner differs");
        owner_=OpenProcess(SYNCHRONIZE,FALSE,pid);
        if(!owner_) throw std::runtime_error("Cannot monitor launcher process");
        return true;
    }
    bool owner_alive() const { return !owner_ || WaitForSingleObject(owner_,0)==WAIT_TIMEOUT; }
    Settings snapshot() const {
        const auto result=WaitForSingleObject(mutex_,50);
        if(result!=WAIT_OBJECT_0 && result!=WAIT_ABANDONED) throw std::runtime_error("Launcher settings lock unavailable");
        const auto copy=shared_->settings; ReleaseMutex(mutex_);
        if(!valid(copy)) throw std::runtime_error("Invalid launcher settings");
        return copy;
    }
    void configure(const Settings& s) {
        if(!valid(s)) throw std::runtime_error("Invalid launcher settings");
        const auto result=WaitForSingleObject(mutex_,50);
        if(result!=WAIT_OBJECT_0 && result!=WAIT_ABANDONED) throw std::runtime_error("Launcher settings lock unavailable");
        shared_->settings=s; InterlockedIncrement(&shared_->settings_serial); ReleaseMutex(mutex_);
    }
};
#else
inline LONG read(volatile LONG& value) { return __atomic_load_n(&value,__ATOMIC_ACQUIRE); }
inline void write(volatile LONG& value,LONG n) { __atomic_store_n(&value,n,__ATOMIC_RELEASE); }
inline LONG increment(volatile LONG& value) { return __atomic_add_fetch(&value,1,__ATOMIC_ACQ_REL); }

// The Linux window runs independently and uses the settings from launch time.
class Channel {
    Shared state_{};
    launcher::Preferences prefs_{};
    bool initialized_=false;
public:
    explicit operator bool() const { return initialized_; }
    Shared* operator->() { return &state_; }
    bool open_environment() {
        if(const char* data=std::getenv("CAPER64_DATA"); data && *data) {
            const auto path=std::filesystem::path(data)/"settings.json";
            if(std::filesystem::exists(path)) prefs_=launcher::deserialize(launcher::read_json(path));
        }
        state_.settings=prefs_.game;
        initialized_=true;
        return true;
    }
    bool owner_alive() const { return true; }
    Settings snapshot() const { return state_.settings; }
    const launcher::Preferences& preferences() const { return prefs_; }
};
#endif
} // namespace scooby::frontend
