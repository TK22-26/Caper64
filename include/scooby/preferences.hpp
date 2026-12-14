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
#include <unistd.h>
#endif
#include <filesystem>
#include <fstream>
#include <json.hpp>
#include "pad_profiles_json.hpp"
#include <stdexcept>
#include <string>

namespace scooby::launcher {
namespace fs=std::filesystem;
using json=nlohmann::json;
struct Preferences {
    frontend::Settings game=[] { frontend::Settings s; s.resolution=1; return s; }();
    std::string revision="1.1";
    int renderer=0; // Vulkan. The launcher resets older renderer selections.
    int width=1280,height=720;
    // Legacy fullscreen means borderless. F11 remembers the last full-screen mode.
    bool fullscreen=false,pause_inactive=false,display_fullscreen=false;
    int display_width=0,display_height=0;
    int verified_display=0; // Last custom fullscreen width/height accepted in the game.
    bool display_fallback=false; // Per session. Never write a transient failure into the profile.
    int window_mode() const { return fullscreen ? (display_fullscreen ? 2 : 1) : 0; }
    void window_mode(int value) {
        fullscreen=value!=0;
        if(fullscreen) display_fullscreen=value==2;
    }
};
inline json serialize(const Preferences& p) {
    const auto& s=p.game;
    if(!frontend::valid(s)) throw std::runtime_error("Invalid game settings");
    return {{"schema",1},{"revision",p.revision},{"renderer",p.renderer},{"resolution",s.resolution},{"filtering",s.filtering},
            {"volume",s.volume},{"muted",s.muted},{"device",s.device},{"deadzone",s.deadzone},
            {"keys",s.keys},{"pad",s.pad},{"reverse_ab",s.reverse_ab},{"fullscreen",p.fullscreen},{"window_width",p.width},
            {"window_height",p.height},{"pause_inactive",p.pause_inactive},
            {"display_fullscreen",p.display_fullscreen},{"display_width",p.display_width},{"display_height",p.display_height},{"verified_display",p.verified_display},
            {"language",frontend::language_codes[s.language]},{"backups",s.backups},
            {"aspect",s.aspect},{"refresh",s.refresh},{"upscaler",s.upscaler},
            {"controller_profiles",frontend::profile_json(s)}};
}
inline Preferences deserialize(const json& j) {
    if(j.at("schema").get<int>()!=1) throw std::runtime_error("Unsupported settings version");
    Preferences p; auto& s=p.game;
    p.revision=j.value("revision",p.revision);
    p.renderer=j.value("renderer",p.renderer);
    s.resolution=j.value("resolution",s.resolution);s.filtering=j.value("filtering",s.filtering);
    s.volume=j.value("volume",s.volume);s.muted=j.value("muted",s.muted);s.device=j.value("device",s.device);
    s.deadzone=j.value("deadzone",s.deadzone);
    if(j.contains("keys")) {
        if(j.at("keys").size()!=s.keys.size()) throw std::runtime_error("Keyboard mapping length differs");
        s.keys=j.at("keys").get<decltype(s.keys)>();
    }
    if(j.contains("pad")) {
        if(j.at("pad").size()!=s.pad.size()) throw std::runtime_error("Gamepad mapping length differs");
        s.pad=j.at("pad").get<decltype(s.pad)>();
    }
    // A complete A/B swap was the workaround in older profiles. Infer it
    // only on migration. Subsequent remaps never change the label setting.
    s.reverse_ab=j.value("reverse_ab",s.pad[0]==14 && s.pad[1]==13);
    frontend::read_profiles(s,j);
    p.fullscreen=j.value("fullscreen",false);p.pause_inactive=j.value("pause_inactive",false);
    p.display_fullscreen=j.value("display_fullscreen",false);
    p.verified_display=j.value("verified_display",0);
    p.display_width=j.value("display_width",0);p.display_height=j.value("display_height",0);
    if((p.display_width || p.display_height) && (p.display_width<640 || p.display_width>16384 ||
       p.display_height<480 || p.display_height>8640)) throw std::runtime_error("Invalid display resolution");
    s.language=frontend::language_index(j.value("language",std::string{"en"}));
    s.backups=j.value("backups",false);
    s.aspect=j.value("aspect",0);s.refresh=j.value("refresh",0);s.upscaler=j.value("upscaler",0);
    p.width=j.value("window_width",p.width);p.height=j.value("window_height",p.height);
    if(!frontend::valid(s) || (p.revision!="1.0" && p.revision!="1.1") || p.width<640 || p.width>7680 ||
       p.height<480 || p.height>4320 || p.renderer<0 || p.renderer>1)
        throw std::runtime_error("Settings contain an unsupported value");
    if(s.resolution!=0 && s.resolution!=1 && s.resolution!=2 && s.resolution!=4)s.resolution=1;
    return p;
}
inline json read_json(const fs::path& path) {
    std::ifstream f(path);
    if(!f) throw std::runtime_error("Cannot read local data");
    return json::parse(f);
}
inline Preferences read_preferences(const fs::path& profile) {
    const auto path=profile/"settings.json";
    const auto settings=fs::exists(path)?read_json(path):json{};
    Preferences result=settings.is_null() ? Preferences{} : deserialize(settings);
    if(!settings.contains("language")) {
        // Import the old text-only choice once. All new decisions live with
        // the rest of the preferences, so both processes use the same value.
        std::ifstream legacy(profile/"language.txt");
        std::string code;
        legacy.width(16);
        if(legacy>>code) result.game.language=frontend::language_index(code);
    }
    return result;
}
inline void atomic_text(const fs::path& path,const std::string& text) {
    fs::create_directories(path.parent_path());
#ifdef _WIN32
    const auto temporary=path.wstring()+L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
    HANDLE file=CreateFileW(temporary.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot write preferences");
    DWORD written=0;
    const bool ok=WriteFile(file,text.data(),DWORD(text.size()),&written,nullptr) && written==text.size() && FlushFileBuffers(file);
    CloseHandle(file);
    if(!ok || !MoveFileExW(temporary.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temporary.c_str());throw std::runtime_error("Cannot save preferences");
    }
#else
    const auto temporary=path.string()+"."+std::to_string(getpid())+".tmp";
    try {
        std::ofstream out;
        out.exceptions(std::ios::badbit | std::ios::failbit);
        out.open(temporary,std::ios::binary);
        out<<text;
        out.close();
        fs::rename(temporary,path);
    } catch (...) {
        std::error_code ignored;
        fs::remove(temporary,ignored);
        throw std::runtime_error("Cannot save preferences");
    }
#endif
}
inline void atomic_json(const fs::path& path,const json& value) {
    atomic_text(path,value.dump(2)+"\n");
}
}
