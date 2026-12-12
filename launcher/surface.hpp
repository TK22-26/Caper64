#pragma once
#include <windows.h>
#include <filesystem>
#include <memory>
#include <RmlUi/Core.h>

class Surface {
    struct Impl;
    std::unique_ptr<Impl> impl_;
public:
    Surface(HWND window,const std::filesystem::path& assets,const std::filesystem::path& log,bool panel=false);
    ~Surface();
    void resize();
    void render();
    void message(HWND source,UINT message,WPARAM w,LPARAM l);
    Rml::ElementDocument* document() const;
    Rml::Context* context() const;
};
