#pragma once
#include "../renderer/renderer_bridge.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#include <filesystem>
#include <cstdio>
#include <stdexcept>
#include <string>
struct GraphicsHost {
#ifdef _WIN32
    HMODULE module=nullptr;
#else
    void* module=nullptr;
#endif
    void* context=nullptr;
    decltype(&scooby_renderer_create) create=nullptr;
    decltype(&scooby_renderer_task) task=nullptr;
    decltype(&scooby_renderer_present) present=nullptr;
    decltype(&scooby_renderer_destroy) destroy=nullptr;
    decltype(&scooby_renderer_error) error=nullptr;
    decltype(&scooby_renderer_input) input=nullptr;
    ScoobyRenderResult last{};
    uint32_t tasks=0, presents=0;
    template<class T> T symbol(const char* name) {
#ifdef _WIN32
        auto function=GetProcAddress(module,name);
#else
        auto function=dlsym(module,name);
#endif
        if(!function) throw std::runtime_error(std::string("Missing renderer export: ") + name);
        return reinterpret_cast<T>(function);
    }
    void unload() {
        if (!module) return;
#ifdef _WIN32
        FreeLibrary(module);
#else
        dlclose(module);
#endif
        module=nullptr;
    }
    GraphicsHost(const std::filesystem::path& path,uint8_t* ram,const uint8_t* header,unsigned api) {
#ifdef _WIN32
        // Delay-loaded shader compiler components live with the renderer.
        if (!SetDllDirectoryW(path.parent_path().c_str())) throw std::runtime_error("Cannot set renderer path");
        module=LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        if(!module) throw std::runtime_error("Cannot load renderer DLL (Windows error " + std::to_string(GetLastError()) + ")");
#else
        module=dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
        if(!module) throw std::runtime_error(dlerror());
#endif
        try {
            create=symbol<decltype(create)>("scooby_renderer_create");
            task=symbol<decltype(task)>("scooby_renderer_task");
            present=symbol<decltype(present)>("scooby_renderer_present");
            destroy=symbol<decltype(destroy)>("scooby_renderer_destroy");
            error=symbol<decltype(error)>("scooby_renderer_error");
            input=symbol<decltype(input)>("scooby_renderer_input");
            context=create(ram,8*1024*1024,header,api);
            if(!context) throw std::runtime_error(error());
        } catch(...) { unload(); throw; }
    }
    void run(const uint8_t* rsp,const uint32_t* vi) {
        if(!task(context,rsp,vi,&last)) throw std::runtime_error(error());
        if(last.abi!=1 || !(last.interrupts&1)) throw std::runtime_error("renderer completion ABI differs");
        ++tasks;
    }
    void update(const uint32_t* vi) {
        if(!present(context,vi)) throw std::runtime_error(error());
        ++presents;
    }
    ScoobyInputSample sample() {
        ScoobyInputSample value{};
        if(!input(context,&value)) throw std::runtime_error("renderer input unavailable");
        return value;
    }
    void close() {
        if(context) { auto* old=context; context=nullptr; if(!destroy(old)) throw std::runtime_error(error()); }
        unload();
    }
    ~GraphicsHost() { if(context) destroy(context); unload(); }
};
