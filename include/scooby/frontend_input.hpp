#pragma once
#include "frontend.hpp"
#ifdef _WIN32
#include <Xinput.h>
#include <SDL_gamecontroller.h>
#include <SDL_version.h>
#else
#include <SDL.h>
#endif
#include <cmath>
#include <string_view>

namespace scooby::frontend {
struct Input { uint16_t buttons=0; int8_t x=0,y=0; };
#ifdef _WIN32
using Gamepad=XINPUT_GAMEPAD;
#else
struct Gamepad {
    uint16_t wButtons=0;
    uint8_t bLeftTrigger=0,bRightTrigger=0;
    int16_t sThumbLX=0,sThumbLY=0,sThumbRX=0,sThumbRY=0;
};

inline constexpr auto key_table=[] {
    std::array<SDL_Keycode,256> keys{};
    for (int i=0;i<26;++i) keys['A'+i]=SDLK_a+i;
    for (int i=0;i<10;++i) keys['0'+i]=SDLK_0+i;
    for (int i=0;i<12;++i) keys[112+i]=SDLK_F1+i;
    for (int i=1;i<=9;++i) keys[96+i]=SDLK_KP_1+i-1;
    keys[8]=SDLK_BACKSPACE; keys[9]=SDLK_TAB; keys[13]=SDLK_RETURN;
    keys[16]=SDLK_LSHIFT; keys[17]=SDLK_LCTRL; keys[18]=SDLK_LALT;
    keys[20]=SDLK_CAPSLOCK; keys[27]=SDLK_ESCAPE; keys[32]=SDLK_SPACE;
    keys[33]=SDLK_PAGEUP; keys[34]=SDLK_PAGEDOWN; keys[35]=SDLK_END;
    keys[36]=SDLK_HOME; keys[37]=SDLK_LEFT; keys[38]=SDLK_UP;
    keys[39]=SDLK_RIGHT; keys[40]=SDLK_DOWN; keys[45]=SDLK_INSERT; keys[46]=SDLK_DELETE;
    keys[96]=SDLK_KP_0; keys[106]=SDLK_KP_MULTIPLY; keys[107]=SDLK_KP_PLUS;
    keys[109]=SDLK_KP_MINUS; keys[110]=SDLK_KP_PERIOD; keys[111]=SDLK_KP_DIVIDE;
    keys[186]=SDLK_SEMICOLON; keys[187]=SDLK_EQUALS; keys[188]=SDLK_COMMA;
    keys[189]=SDLK_MINUS; keys[190]=SDLK_PERIOD; keys[191]=SDLK_SLASH;
    keys[192]=SDLK_BACKQUOTE; keys[219]=SDLK_LEFTBRACKET; keys[220]=SDLK_BACKSLASH;
    keys[221]=SDLK_RIGHTBRACKET; keys[222]=SDLK_QUOTE;
    return keys;
}();
inline SDL_Keycode key_symbol(int code) {
    return code>0 && code<256 ? key_table[code] : SDLK_UNKNOWN;
}
inline int key_code(SDL_Keycode key) {
    switch(key) {
        case SDLK_UNKNOWN: return 0;
        case SDLK_RSHIFT: return 16;
        case SDLK_RCTRL: return 17;
        case SDLK_RALT: return 18;
        case SDLK_KP_ENTER: return 13;
        default: break;
    }
    const auto match=std::find(key_table.begin(),key_table.end(),key);
    return match==key_table.end() ? 0 : int(match-key_table.begin());
}
#endif

// Prefer the game controller type exposed by the active driver. A Steam
// Input virtual Xbox pad can only identify itself as Xbox. Keep the name
// checks narrow for devices that SDL's older type table does not recognize.
inline PadFamily controller_family(SDL_GameControllerType type,std::string_view name) {
    auto mentions=[&](const char* label){return name.find(label)!=std::string_view::npos;};
    if(mentions("Steam Deck"))return PadFamily::steam_deck;
    switch(type) {
    case SDL_CONTROLLER_TYPE_XBOX360: case SDL_CONTROLLER_TYPE_XBOXONE:return PadFamily::xbox;
    case SDL_CONTROLLER_TYPE_PS3: case SDL_CONTROLLER_TYPE_PS4:return PadFamily::dualshock;
#if SDL_VERSION_ATLEAST(2,0,14)
    case SDL_CONTROLLER_TYPE_PS5:return PadFamily::dualsense;
#endif
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:return PadFamily::switch_pro;
    default:break;
    }
    if(mentions("DualSense"))return PadFamily::dualsense;
    if(mentions("DualShock") || mentions("DUALSHOCK"))return PadFamily::dualshock;
    if(mentions("Switch Pro") || mentions("Nintendo Switch"))return PadFamily::switch_pro;
    return PadFamily::generic;
}
#ifndef _WIN32
inline PadFamily controller_family(SDL_GameController* controller) {
    if(!controller || !SDL_GameControllerGetAttached(controller))return PadFamily::none;
    const auto* name=SDL_GameControllerName(controller);
    return controller_family(SDL_GameControllerGetType(controller),name ? name : "");
}
#endif

// Both hosts use the same binding numbers and axis convention. Windows
// supplies these two functions from the SDL library in the runtime folder.
inline Gamepad poll_pad(SDL_GameController* controller,
                        decltype(&SDL_GameControllerGetButton) button = SDL_GameControllerGetButton,
                        decltype(&SDL_GameControllerGetAxis) get_axis = SDL_GameControllerGetAxis) {
    Gamepad state{};
    if(!controller) return state;
    static constexpr SDL_GameControllerButton buttons[16]={
        SDL_CONTROLLER_BUTTON_DPAD_UP,SDL_CONTROLLER_BUTTON_DPAD_DOWN,
        SDL_CONTROLLER_BUTTON_DPAD_LEFT,SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
        SDL_CONTROLLER_BUTTON_START,SDL_CONTROLLER_BUTTON_BACK,
        SDL_CONTROLLER_BUTTON_LEFTSTICK,SDL_CONTROLLER_BUTTON_RIGHTSTICK,
        SDL_CONTROLLER_BUTTON_LEFTSHOULDER,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
        SDL_CONTROLLER_BUTTON_INVALID,SDL_CONTROLLER_BUTTON_INVALID,
        SDL_CONTROLLER_BUTTON_A,SDL_CONTROLLER_BUTTON_B,SDL_CONTROLLER_BUTTON_X,SDL_CONTROLLER_BUTTON_Y};
    for(int i=0;i<16;++i)
        if(buttons[i]!=SDL_CONTROLLER_BUTTON_INVALID && button(controller,buttons[i]))
            state.wButtons|=uint16_t(1u<<i);
    const auto axis=[=](SDL_GameControllerAxis a){ return get_axis(controller,a); };
    state.sThumbLX=axis(SDL_CONTROLLER_AXIS_LEFTX);
    state.sThumbRX=axis(SDL_CONTROLLER_AXIS_RIGHTX);
    state.sThumbLY=int16_t(std::min(32767,-axis(SDL_CONTROLLER_AXIS_LEFTY)));
    state.sThumbRY=int16_t(std::min(32767,-axis(SDL_CONTROLLER_AXIS_RIGHTY)));
    state.bLeftTrigger=uint8_t(std::max(0,int(axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT)))>>7);
    state.bRightTrigger=uint8_t(std::max(0,int(axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT)))>>7);
    return state;
}
inline bool pad_pressed(const Gamepad& p,int binding) {
    if(binding>=1 && binding<=16) return (p.wButtons & (1u<<(binding-1)))!=0;
    if(binding==17) return p.bLeftTrigger>64;
    if(binding==18) return p.bRightTrigger>64;
    if(binding==19) return p.sThumbRY>16384;
    if(binding==20) return p.sThumbRY< -16384;
    if(binding==21) return p.sThumbRX< -16384;
    if(binding==22) return p.sThumbRX>16384;
    return false;
}

// The only attached pad can still navigate back from an empty slot or
// Keyboard only. Its buttons must not become N64 input or new bindings.
struct MenuPad {
    Gamepad pad{};
    bool available=false,selected_connected=false;
};

class PadTransition {
    int64_t previous=-1;
    bool selected=false;
    Gamepad held{};
public:
    MenuPad sample(int64_t id,bool active,Gamepad pad) {
        if(id<0) { previous=-1;selected=false;held={};return {}; }
        if(previous!=id || selected!=active) {
            previous=id;
            selected=active;
            held=pad;
        }
        // Suppress only inputs held across a hotplug or assignment change.
        // A fresh press on another button can immediately navigate the menu.
        held.wButtons&=pad.wButtons;
        pad.wButtons&=uint16_t(~held.wButtons);
        const auto filter=[](auto& old,auto& now,int threshold) {
            if(std::abs(int(old))<=threshold || std::abs(int(now))<=threshold || (int(old)<0)!=(int(now)<0))
                old=0;
            else now=0;
        };
        filter(held.bLeftTrigger,pad.bLeftTrigger,64);
        filter(held.bRightTrigger,pad.bRightTrigger,64);
        filter(held.sThumbRX,pad.sThumbRX,16384);
        filter(held.sThumbRY,pad.sThumbRY,16384);
        filter(held.sThumbLX,pad.sThumbLX,5000);
        filter(held.sThumbLY,pad.sThumbLY,5000);
        return {pad,true,active};
    }
};

#ifndef _WIN32
// SDL numbers all joysticks, including devices that aren't game controllers.
// The launcher and game both number just the first four supported pads.
class SdlPad {
    SDL_GameController* handle=nullptr;
    SDL_JoystickID id=-1;
    bool selected=false;
    PadTransition transition;
    bool use(int index) {
        const auto instance=SDL_JoystickGetDeviceInstanceID(index);
        if(instance<0)return false;
        if(instance==id && attached())return true;
        auto* next=SDL_GameControllerOpen(index);
        if(!next)return false;
        if(handle)SDL_GameControllerClose(handle);
        handle=next;
        id=instance;
        return true;
    }
public:
    SdlPad()=default;
    SdlPad(const SdlPad&)=delete;
    SdlPad& operator=(const SdlPad&)=delete;
    ~SdlPad(){reset();}
    void reset() {
        if(handle)SDL_GameControllerClose(handle);
        handle=nullptr;id=-1;selected=false;transition={};
    }
    SDL_GameController* get() const {return handle;}
    bool attached() const {return handle && SDL_GameControllerGetAttached(handle);}
    bool selected_connected() const {return selected && attached();}
    PadFamily family() const {return selected_connected() ? controller_family(handle) : PadFamily::none;}
    void connect(int wanted) {
        int indices[4]{},count=0;
        const int devices=SDL_NumJoysticks();
        for(int i=0;i<devices && count<4;++i)
            if(SDL_IsGameController(i))indices[count++]=i;
        if(wanted>0 && wanted<=count && use(indices[wanted-1])) {selected=true;return;}
        for(int i=0;i<count;++i)
            if(i+1!=wanted && use(indices[i])) {selected=wanted<0;return;}
        reset();
    }
    MenuPad sample() {
        return attached()?transition.sample(id,selected,poll_pad(handle)):transition.sample(-1,false,{});
    }
};
#endif

inline Input map_input(const Settings& s,const std::array<bool,256>& keys,const Gamepad* pad) {
    Input out;
    for(unsigned i=0;i<n64_buttons.size();++i)
        if((s.keys[i] && keys[s.keys[i]]) || (pad && pad_pressed(*pad,s.pad[i]))) out.buttons|=n64_buttons[i];
    auto down=[&](unsigned i){return s.keys[i] && keys[s.keys[i]];};
    int x=80*(int(down(17))-int(down(16))),y=80*(int(down(14))-int(down(15)));
    if(pad && !x && !y) {
        const double px=pad->sThumbLX/32768.0,py=pad->sThumbLY/32768.0;
        const double length=std::hypot(px,py),deadzone=s.deadzone/100.0;
        if(length>deadzone) {
            double strength=std::min(1.0,(length-deadzone)/(1.0-deadzone));
            // Vary the response inside the range without ever losing a run
            // at full deflection, or changing the legacy path at 100%.
            if(s.sensitivity!=100)strength=std::pow(strength,100.0/s.sensitivity);
            x=int(std::round(80.0*strength*px/length)); y=int(std::round(80.0*strength*py/length));
        }
    }
    out.x=int8_t(x);out.y=int8_t(y);return out;
}
}
