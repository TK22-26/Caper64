#pragma once
#include "frontend_input.hpp"
#include <SDL.h>

namespace scooby::frontend {

// A single owner polls all four slots in each process. The launcher closes
// its handles before starting the game, including when Play came from a pad.
class WindowsControllers {
    struct Slot {
        bool xbox=false;
        SDL_GameController* pad=nullptr;
        SDL_JoystickID id=-1;
        std::string name;
        bool connected() const {return xbox || pad;}
    };
    std::array<Slot,4> slots{};
    ULONGLONG next_scan=0;
    HMODULE library=nullptr;
    bool started=false,initialized=false;
    int controller_events=0,joystick_events=0;

    // The renderer and the launcher both use bin/SDL2.dll. Resolve the API
    // explicitly so the launcher can still use XInput if SDL is unavailable.
#define CAPER_PAD_API(X) \
    X(SetHint) X(InitSubSystem) X(QuitSubSystem) X(JoystickEventState) \
    X(GameControllerEventState) X(GameControllerUpdate) X(NumJoysticks) \
    X(IsGameController) X(JoystickGetDeviceInstanceID) X(JoystickGetDeviceGUID) \
    X(GameControllerTypeForIndex) X(GameControllerOpen) X(GameControllerClose) \
    X(GameControllerGetAttached) X(GameControllerGetButton) X(GameControllerGetAxis) \
    X(GameControllerName)
#define DECLARE_PAD_API(name) decltype(&SDL_##name) name=nullptr;
    CAPER_PAD_API(DECLARE_PAD_API)
#undef DECLARE_PAD_API

    bool initialize(const std::filesystem::path& directory) {
        if(directory.empty()) {
            // RT64 is linked to the copy beside the renderer. Take a reference
            // to that loaded module without searching PATH or the working directory.
            if(!GetModuleHandleExW(0,L"SDL2.dll",&library))return false;
        } else {
            if(!directory.is_absolute())return false;
            library=LoadLibraryExW((directory/L"SDL2.dll").c_str(),nullptr,
                LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
            if(!library)return false;
        }
#define LOAD_PAD_API(name) \
        name=reinterpret_cast<decltype(name)>(GetProcAddress(library,"SDL_" #name)); \
        if(!name)return false;
        CAPER_PAD_API(LOAD_PAD_API)
#undef LOAD_PAD_API
#undef CAPER_PAD_API
        SetHint(SDL_HINT_JOYSTICK_HIDAPI_SWITCH,"1");
        SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS,"1");
        // Neither native window belongs to SDL. The hosts enforce focus.
        SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
        if(InitSubSystem(SDL_INIT_GAMECONTROLLER)!=0)return false;
        controller_events=GameControllerEventState(SDL_QUERY);
        joystick_events=JoystickEventState(SDL_QUERY);
        GameControllerEventState(SDL_DISABLE);
        JoystickEventState(SDL_DISABLE);
        return true;
    }
    void clear(Slot& slot) {
        if(slot.pad)GameControllerClose(slot.pad);
        slot={};
    }
    void discover() {
        for(unsigned i=0;i<slots.size();++i) {
            XINPUT_STATE state{};
            auto& slot=slots[i];
            const bool xbox=XInputGetState(i,&state)==ERROR_SUCCESS;
            if(xbox!=slot.xbox) {
                clear(slot);
                slot.xbox=xbox;
                if(xbox)slot.name="Xbox Controller "+std::to_string(i+1);
            }
        }
        if(!initialized)return;
        const int count=NumJoysticks();
        for(int i=0;i<count;++i) {
            auto free=std::find_if(slots.begin(),slots.end(),[](const Slot& s){return !s.connected();});
            if(free==slots.end())break;
            const auto id=JoystickGetDeviceInstanceID(i);
            if(id<0 || !IsGameController(i) ||
               std::any_of(slots.begin(),slots.end(),[id](const Slot& s){return s.id==id;}))continue;
            // Don't open a second handle to a native Xbox pad through SDL.
            const auto type=GameControllerTypeForIndex(i);
            if(JoystickGetDeviceGUID(i).data[14]=='x' ||
               type==SDL_CONTROLLER_TYPE_XBOX360 || type==SDL_CONTROLLER_TYPE_XBOXONE)continue;
            auto* pad=GameControllerOpen(i);
            if(!pad)continue;
            free->pad=pad;
            free->id=id;
            auto* name=GameControllerName(pad);
            free->name=name && *name ? name : "Controller "+std::to_string(free-slots.begin()+1);
        }
    }
public:
    WindowsControllers()=default;
    WindowsControllers(const WindowsControllers&)=delete;
    WindowsControllers& operator=(const WindowsControllers&)=delete;
    ~WindowsControllers(){close();}

    void open(const std::filesystem::path& directory={}) {
        if(started)return;
        started=true;
        initialized=initialize(directory);
        next_scan=0;
    }
    void close() {
        for(auto& slot:slots)clear(slot);
        if(initialized) {
            JoystickEventState(joystick_events);
            GameControllerEventState(controller_events);
            QuitSubSystem(SDL_INIT_GAMECONTROLLER);
        }
        if(library)FreeLibrary(library);
        library=nullptr;
        started=initialized=false;
    }
    void update() {
        if(!started)return;
        if(initialized) {
            GameControllerUpdate();
            for(auto& slot:slots)if(slot.pad && !GameControllerGetAttached(slot.pad)){
                clear(slot);
                next_scan=0;
            }
        }
        auto now=GetTickCount64();
        if(now>=next_scan) {
            next_scan=now+500;
            discover();
        }
    }
    // Device -1 means first connected, 0 means keyboard, 1..4 select a slot.
    int selected(int device) const {
        for(int i=0;i<int(slots.size());++i)
            if((device==-1 || device==i+1) && slots[i].connected())return i+1;
        return 0;
    }
    const std::string& name(int slot) const {return slots[slot-1].name;}
    bool poll(int device,Gamepad& out) {
        out={};
        const int index=selected(device);
        if(!index)return false;
        auto& slot=slots[index-1];
        if(slot.pad) {
            out=poll_pad(slot.pad,GameControllerGetButton,GameControllerGetAxis);
            return true;
        }
        XINPUT_STATE state{};
        if(XInputGetState(index-1,&state)!=ERROR_SUCCESS) {
            clear(slot);
            next_scan=0;
            return false;
        }
        out=state.Gamepad;
        return true;
    }
};
}
