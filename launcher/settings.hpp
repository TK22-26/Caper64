#pragma once
#include "scooby/frontend.hpp"
#include "scooby/preferences.hpp"
#ifndef _WIN32
#include <unistd.h>
#endif

namespace scooby::launcher {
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
struct Viewport {int x,y,width,height;};
inline Viewport viewport(int width,int height) {
    const int w=std::max(1,width),h=std::max(1,height);
    if(w*3>h*4) {const int fit=std::max(1,h*4/3);return {(w-fit)/2,0,fit,h};}
    const int fit=std::max(1,w*3/4);return {0,(h-fit)/2,w,fit};
}
inline int pause_reasons(bool manual,bool modal,bool inactive,bool pause_inactive) {
    return (manual?1:0)|(modal?2:0)|(inactive && pause_inactive?4:0);
}
}
