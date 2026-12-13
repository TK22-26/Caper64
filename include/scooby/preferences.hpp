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
    bool fullscreen=false,pause_inactive=false;
};
inline json serialize(const Preferences& p) {
    const auto& s=p.game;
    return {{"schema",1},{"revision",p.revision},{"renderer",p.renderer},{"resolution",s.resolution},{"filtering",s.filtering},
            {"volume",s.volume},{"muted",s.muted},{"device",s.device},{"deadzone",s.deadzone},
            {"keys",s.keys},{"pad",s.pad},{"reverse_ab",s.reverse_ab},{"fullscreen",p.fullscreen},{"window_width",p.width},
            {"window_height",p.height},{"pause_inactive",p.pause_inactive}};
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
    p.fullscreen=j.value("fullscreen",false);p.pause_inactive=j.value("pause_inactive",false);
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
