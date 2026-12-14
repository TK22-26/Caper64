#pragma once
#include "frontend_input.hpp"
#include <SDL.h>
#include <atomic>

namespace scooby::frontend {

// Enumerate the slots without opening all the pads. Acquiring a Switch Pro
// can change its report mode even when another process is already using it.
class WindowsControllers {
    struct Slot {
        bool xbox=false;
        SDL_GameController* pad=nullptr;
        SDL_JoystickID id=-1;
        std::string name;
        PadFamily family=PadFamily::none;
        bool connected() const {return xbox || id>=0;}
    };
    std::array<Slot,4> slots{};
    PadTransition transition;
    ULONGLONG next_scan=0;
    HMODULE library=nullptr;
    bool started=false,initialized=false;
    int controller_events=0,joystick_events=0;
    decltype(&SDL_GameControllerRumble) GameControllerRumble=nullptr;
    int vibrating=-1;
    std::atomic<int> xbox_motor{-1};
    PTP_TIMER motor_timer=nullptr;

    // XInput has no duration parameter. End the pulse even when rendering
    // stalls, and drain that callback before reusing a device or unloading.
    void end_motor() {
        const int slot=xbox_motor.exchange(-1);
        if(slot>=0) {
            XINPUT_VIBRATION stop{};
            XInputSetState(slot,&stop);
        }
    }
    static void CALLBACK expire_motor(PTP_CALLBACK_INSTANCE,void* owner,PTP_TIMER) {
        static_cast<WindowsControllers*>(owner)->end_motor();
    }

    // The renderer and the launcher both use bin/SDL2.dll. Resolve the API
    // explicitly so the launcher can still use XInput if SDL is unavailable.
#define CAPER_PAD_API(X) \
    X(SetHint) X(InitSubSystem) X(QuitSubSystem) X(JoystickEventState) \
    X(GameControllerEventState) X(GameControllerUpdate) X(NumJoysticks) \
    X(IsGameController) X(JoystickGetDeviceInstanceID) X(JoystickGetDeviceGUID) \
    X(GameControllerTypeForIndex) X(GameControllerOpen) X(GameControllerClose) \
    X(GameControllerGetAttached) X(GameControllerGetButton) X(GameControllerGetAxis) \
    X(GameControllerNameForIndex)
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
        GameControllerRumble=reinterpret_cast<decltype(GameControllerRumble)>(
            GetProcAddress(library,"SDL_GameControllerRumble"));
        SetHint(SDL_HINT_JOYSTICK_HIDAPI_SWITCH,"1");
        SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS,"1");
        // Neither native window belongs to SDL. Each host decides when to poll.
        SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
        if(InitSubSystem(SDL_INIT_GAMECONTROLLER)!=0)return false;
        controller_events=GameControllerEventState(SDL_QUERY);
        joystick_events=JoystickEventState(SDL_QUERY);
        GameControllerEventState(SDL_DISABLE);
        JoystickEventState(SDL_DISABLE);
        return true;
    }
    void release_pad(Slot& slot) {
        if(vibrating>=0 && &slots[vibrating]==&slot)stop_rumble();
        if(slot.pad)GameControllerClose(slot.pad);
        slot.pad=nullptr;
    }
    void clear(Slot& slot) {
        release_pad(slot);
        slot={};
    }
    int device_index(SDL_JoystickID id) const {
        const int count=NumJoysticks();
        for(int i=0;i<count;++i)if(JoystickGetDeviceInstanceID(i)==id)return i;
        return -1;
    }
    void discover() {
        for(unsigned i=0;i<slots.size();++i) {
            XINPUT_STATE state{};
            auto& slot=slots[i];
            const bool xbox=XInputGetState(i,&state)==ERROR_SUCCESS;
            if(xbox!=slot.xbox) {
                clear(slot);
                slot.xbox=xbox;
                if(xbox) {
                    slot.name="Xbox Controller "+std::to_string(i+1);
                    slot.family=PadFamily::xbox;
                }
            }
        }
        if(!initialized)return;
        for(auto& slot:slots)
            if(slot.id>=0 && device_index(slot.id)<0)clear(slot);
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
            free->id=id;
            const auto* name=GameControllerNameForIndex(i);
            free->name=name && *name ? name : "Controller "+std::to_string(free-slots.begin()+1);
            free->family=controller_family(type,free->name);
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
        transition={};
        for(auto& slot:slots)clear(slot);
        if(motor_timer)CloseThreadpoolTimer(motor_timer);
        motor_timer=nullptr;
        GameControllerRumble=nullptr;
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
    PadFamily family(int device) const {
        const int i=selected(device);
        return i ? slots[i-1].family : PadFamily::none;
    }
    void stop_rumble() {
        if(vibrating<0)return;
        const auto& slot=slots[vibrating];
        if(slot.xbox) {
            SetThreadpoolTimer(motor_timer,nullptr,0,0);
            WaitForThreadpoolTimerCallbacks(motor_timer,TRUE);
            end_motor();
        } else if(GameControllerRumble && slot.pad) {
            GameControllerRumble(slot.pad,0,0,0);
        }
        vibrating=-1;
    }
    void rumble(int device,uint16_t low,uint16_t high,uint32_t ms) {
        stop_rumble();
        const int index=selected(device)-1;
        if(index<0 || !ms || !(low|high))return;
        const auto& slot=slots[index];
        if(slot.xbox) {
            if(!motor_timer)motor_timer=CreateThreadpoolTimer(expire_motor,this,nullptr);
            if(!motor_timer)return;
            XINPUT_VIBRATION pulse{low,high};
            if(XInputSetState(index,&pulse)!=ERROR_SUCCESS)return;
            xbox_motor.store(index);
            LARGE_INTEGER delay{};
            delay.QuadPart=-10000LL*ms;
            FILETIME due{delay.LowPart,DWORD(delay.HighPart)};
            SetThreadpoolTimer(motor_timer,&due,0,0);
        } else if(!slot.pad || !GameControllerRumble || GameControllerRumble(slot.pad,low,high,ms)!=0) {
            return;
        }
        vibrating=index;
    }
    void reconnect() {
        // An attached handle can stop reporting after the pad switches
        // transports. Preserve stable slots and reopen on the next poll.
        for(auto& slot:slots)release_pad(slot);
        transition={};
        next_scan=0;
    }
    bool poll(int device,Gamepad& out) {
        return poll_slot(selected(device),out);
    }
    MenuPad poll_menu(int wanted) {
        // Resolve once before polling. A failed poll of the vacant slot
        // followed by a second poll would close and reopen the working pad.
        const int selected_slot=selected(wanted);
        const int slot=selected_slot?selected_slot:selected(-1);
        Gamepad pad{};
        if(!poll_slot(slot,pad))return transition.sample(-1,false,{});
        const auto& source=slots[slot-1];
        const int64_t identity=source.xbox ? 0x100000000LL+slot : source.id;
        return transition.sample(identity,selected_slot!=0,pad);
    }
private:
    bool poll_slot(int index,Gamepad& out) {
        out={};
        if(vibrating>=0 && index!=vibrating+1)stop_rumble();
        for(int i=0;i<int(slots.size());++i)
            if(i+1!=index && slots[i].pad)release_pad(slots[i]);
        if(!index)return false;
        auto& slot=slots[index-1];
        if(!slot.xbox) {
            if(!slot.pad) {
                const int current=device_index(slot.id);
                if(current>=0)slot.pad=GameControllerOpen(current);
                if(!slot.pad) {
                    clear(slot);
                    return false;
                }
            }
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
