#pragma once
#include "frontend.hpp"
#ifdef _WIN32
#include <Xinput.h>
#include <SDL_gamecontroller.h>
#else
#include <SDL.h>
#endif
#include <cmath>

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
            const double strength=std::min(1.0,(length-deadzone)/(1.0-deadzone));
            x=int(std::round(80.0*strength*px/length)); y=int(std::round(80.0*strength*py/length));
        }
    }
    out.x=int8_t(x);out.y=int8_t(y);return out;
}
}
