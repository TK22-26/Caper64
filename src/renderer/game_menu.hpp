#pragma once

#include "imgui/imgui.h"
#include "scooby/preferences.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>

namespace caper::menu {
enum class Action { none, apply, resume, quit };

namespace detail {
using scooby::frontend::action_names;
using scooby::frontend::Settings;
using scooby::launcher::Preferences;

enum class Dialog { closed, leave, binding, listen, conflict };
struct Input {
    std::array<bool, 256> keys{};
    uint32_t buttons = 0;
};
struct Selection {
    int tab = 0, row = 0, first = 0, column = 0;
    Dialog dialog = Dialog::closed;
    int choice = 0, candidate = 0;
    double deadline = 0, held_b = 0;
    bool ready = false, using_pad = false;
    void show(Dialog next) {
        dialog = next;
        choice = 0;
        ready = false;
        held_b = 0;
    }
};
// The renderer owns one menu on the present thread. No platform calls or
// preferences writes happen here. The owner applies each completed edit.
inline Input input;
inline Selection selection;

inline std::string key_name(int key) {
    if ((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9')) return std::string(1, char(key));
    if (key >= 112 && key <= 123) return "F" + std::to_string(key - 111);
    if (key >= 96 && key <= 105) return "Num " + std::to_string(key - 96);
    switch (key) {
        case 0: return "Unbound";
        case 8: return "Backspace";
        case 9: return "Tab";
        case 13: return "Enter";
        case 16: return "Shift";
        case 17: return "Ctrl";
        case 18: return "Alt";
        case 20: return "Caps Lock";
        case 32: return "Space";
        case 33: return "Page Up";
        case 34: return "Page Down";
        case 35: return "End";
        case 36: return "Home";
        case 37: return "Left";
        case 38: return "Up";
        case 39: return "Right";
        case 40: return "Down";
        case 45: return "Insert";
        case 46: return "Delete";
        case 106: return "Num *";
        case 107: return "Num +";
        case 109: return "Num -";
        case 110: return "Num .";
        case 111: return "Num /";
        case 186: return ";";
        case 187: return "=";
        case 188: return ",";
        case 189: return "-";
        case 190: return ".";
        case 191: return "/";
        case 192: return "~";
        case 219: return "[";
        case 220: return "\\";
        case 221: return "]";
        case 222: return "'";
        default: return "Key " + std::to_string(key);
    }
}
inline std::string pad_name(int button) {
    constexpr const char* names[] = {"Unbound", "D-pad up", "D-pad down", "D-pad left",
        "D-pad right", "Start", "Back", "LS click", "RS click", "LB", "RB", "Button 11",
        "Button 12", "A", "B", "X", "Y", "LT", "RT", "RS up", "RS down", "RS left", "RS right"};
    return button >= 0 && button <= 22 ? names[button] : "Unbound";
}

constexpr ImU32 ink = IM_COL32(26, 19, 43, 255), paper = IM_COL32(249, 245, 255, 255);
constexpr ImU32 lime = IM_COL32(183, 238, 129, 255), lilac = IM_COL32(204, 191, 231, 255);
constexpr ImU32 plum = IM_COL32(48, 38, 75, 255), active = IM_COL32(66, 52, 99, 255);
constexpr ImU32 edge = IM_COL32(87, 70, 120, 255), peach = IM_COL32(255, 180, 140, 255);

struct Rect {
    float x, y, w, h;
    float cx() const { return x + w * .5f; }
    float cy() const { return y + h * .5f; }
};

struct Canvas {
    ImDrawList* list = ImGui::GetForegroundDrawList();
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 origin = ImGui::GetMainViewport()->Pos;
    float scale = (std::min)(io.DisplaySize.x / 792.f, io.DisplaySize.y / 620.f);
    float ox = origin.x + (io.DisplaySize.x - 744 * scale) * .5f;
    float oy = origin.y + (io.DisplaySize.y - 576 * scale) * .5f;
    ImVec2 pt(float x, float y) const { return {ox + x * scale, oy + y * scale}; }
    bool over(Rect r) const {
        return ImGui::IsMouseHoveringRect(pt(r.x, r.y), pt(r.x + r.w, r.y + r.h), false);
    }
    void dim(ImU32 color) const {
        list->AddRectFilled(origin, {origin.x + io.DisplaySize.x, origin.y + io.DisplaySize.y}, color);
    }
    void fill(Rect r, ImU32 color, float radius = 10) const {
        list->AddRectFilled(pt(r.x, r.y), pt(r.x+r.w, r.y+r.h), color, radius*scale);
    }
    void ring(Rect r, ImU32 color, float radius = 10, float width = 2) const {
        list->AddRect(pt(r.x, r.y), pt(r.x+r.w, r.y+r.h), color, radius*scale, 0, width*scale);
    }
    void line(float x, float y, float x2, float y2, ImU32 color, float width = 2) const {
        list->AddLine(pt(x, y), pt(x2, y2), color, width*scale);
    }
    void dot(float x, float y, float radius, ImU32 color) const {
        list->AddCircleFilled(pt(x, y), radius*scale, color);
    }
    void text(float x, float y, float size, ImU32 color, const std::string& s,
              float limit = 680, float align = 0) const {
        auto* font = ImGui::GetFont();
        auto span = font->CalcTextSizeA(size, 1e5f, 0, s.c_str());
        if (span.x > limit) {
            size *= limit / span.x;
            span.x = limit;
        }
        const ImVec2 at = pt(x - span.x*align, y - size*.5f);
        list->AddText(font, size*scale, at, color, s.c_str());
        // ImGui uses the variable font's lightest master. Composite an offset
        // second strike for readable strokes even at the smallest window size.
        const float offset = (std::max)(1.f,std::round(size*scale*.025f));
        list->AddText(font, size*scale, {at.x+offset,at.y}, color, s.c_str());
    }
    void center(Rect r, float size, ImU32 color, const std::string& s) const {
        text(r.cx(), r.cy(), size, color, s, r.w-12, .5f);
    }
    void arrow(float x, float y, int direction, ImU32 color, bool vertical = false) const {
        const float d = float(direction) * 3;
        for (float end : {-5.f, 5.f}) {
            if (vertical) line(x+end,y-d,x,y+d,color,2.4f);
            else line(x-d,y+end,x+d,y,color,2.4f);
        }
    }
    void icon(int which, float x, float y, ImU32 color) const {
        if (which == 0) {
            ring({x-11, y-9, 22, 15}, color, 3);
            line(x,y+6,x,y+10,color);
            line(x-6,y+10,x+6,y+10,color);
        } else if (which == 1) {
            fill({x-11,y-4,7,8},color,1);
            list->AddTriangleFilled(pt(x-9,y),pt(x+1,y-10),pt(x+1,y+10),color);
            for (float r : {5.f, 10.f}) {
                list->PathArcTo(pt(x,y),r*scale,-.76f,.76f);
                list->PathStroke(color,0,2*scale);
            }
        } else if (which == 2) {
            ring({x-13,y-8,26,16},color,7);
            line(x-9,y,x-3,y,color);
            line(x-6,y-3,x-6,y+3,color);
            dot(x+4,y+2,1.6f,color);
            dot(x+8,y-2,1.6f,color);
        } else {
            list->AddCircle(pt(x,y),10*scale,color,0,2*scale);
            dot(x,y-4,1.5f,color);
            line(x,y-1,x,y+6,color,2.5f);
        }
    }
    void heading(bool in_game) const {
        dim(IM_COL32(10, 5, 20, 180));
        fill({-4,4,752,580},IM_COL32(6,2,14,120),28);
        fill({0,0,744,576},ink,24);
        ring({0,0,744,576},edge,24,1.5f);
        // A crescent and two four-point stars echo the launcher's night sky.
        dot(50,39,18,lime);
        dot(57,33,16,ink);
        for (auto p : {ImVec2(57,37),ImVec2(69,24)}) {
            line(p.x,p.y-4,p.x,p.y+4,paper);
            line(p.x-4,p.y,p.x+4,p.y,paper);
        }
        text(84,39,38,paper,"Caper64",130);
        line(228,25,228,53,edge,1);
        text(246,40,22,lilac,in_game ? "Game menu" : "Launcher settings");
        if (!in_game) {
            icon(2,692,39,lime);
            return;
        }
        fill({587,21,129,36},plum,18);
        for (float x : {607.f,613.f}) fill({x,33,3,12},lime,1);
        text(627,39,19,lime,"Paused",80);
    }
};

struct Panel : Canvas {
    Preferences& prefs;
    Selection& s;
    const bool in_game;
    bool first, click, moved, select = false, back = false;
    int horizontal = 0, vertical = 0;
    Action action = Action::none;
    Panel(Preferences& p, bool opening, bool playing) : prefs(p), s(selection), in_game(playing), first(opening) {
        if (first) s = Selection{};
        click = !first && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
        moved = click || io.MouseDelta.x != 0 || io.MouseDelta.y != 0;
    }

    int count() const {
        constexpr int counts[] = {4, 2, 2 + int(scooby::frontend::action_count), 0};
        return counts[s.tab];
    }
    bool pressed(ImGuiKey key, bool repeat = false) {
        if (first || !ImGui::IsKeyPressed(key,repeat)) return false;
        s.using_pad = key >= ImGuiKey_GamepadStart && key <= ImGuiKey_GamepadRStickDown;
        return true;
    }
    void controls() {
        if (moved) s.using_pad = false;
        select = pressed(ImGuiKey_Enter) || pressed(ImGuiKey_Space) || pressed(ImGuiKey_GamepadFaceDown);
        back = pressed(ImGuiKey_Escape) || pressed(ImGuiKey_GamepadFaceRight);
        horizontal = int(pressed(ImGuiKey_RightArrow,true) || pressed(ImGuiKey_GamepadDpadRight,true) ||
                         pressed(ImGuiKey_GamepadLStickRight,true)) -
                     int(pressed(ImGuiKey_LeftArrow,true) || pressed(ImGuiKey_GamepadDpadLeft,true) ||
                         pressed(ImGuiKey_GamepadLStickLeft,true));
        vertical = int(pressed(ImGuiKey_DownArrow,true) || pressed(ImGuiKey_GamepadDpadDown,true) ||
                       pressed(ImGuiKey_GamepadLStickDown,true)) -
                   int(pressed(ImGuiKey_UpArrow,true) || pressed(ImGuiKey_GamepadDpadUp,true) ||
                       pressed(ImGuiKey_GamepadLStickUp,true));
    }
    void switch_tab(int i) {
        s.tab = (i + 4) % 4;
        s.row = s.first = s.column = 0;
    }
    void tabs() {
        constexpr const char* names[] = {"Video", "Audio", "Controls", "About"};
        for (int i = 0; i < 4; ++i) {
            Rect r{28 + 174.f*i, 77, 166, 48};
            bool hover = s.dialog == Dialog::closed && over(r);
            if (hover && click) switch_tab(i);
            bool on = s.tab == i;
            fill(r,on ? lime : hover ? active : plum,13);
            icon(i,r.x+30,r.cy(),on ? ink : lilac);
            text(r.x+52,r.cy(),23,on ? ink : paper,names[i],107);
        }
    }
    void navigate() {
        if (back) { action = Action::resume; return; }
        if (pressed(ImGuiKey_PageDown) || pressed(ImGuiKey_GamepadR1)) switch_tab(s.tab + 1);
        if (pressed(ImGuiKey_PageUp) || pressed(ImGuiKey_GamepadL1)) switch_tab(s.tab - 1);
        int total = count() + (in_game ? 2 : 1);
        if (vertical) s.row = (s.row + total + vertical) % total;
        if (in_game && s.row >= count() && horizontal) s.row = count() + (horizontal > 0);
        if (s.tab == 2) {
            if (io.MouseWheel != 0 && !first) {
                s.first = std::clamp(s.first + (io.MouseWheel < 0 ? 1 : -1),0,count()-6);
                s.row = std::clamp(s.row,s.first+2,s.first+5);
            }
            if (s.row >= 2 && s.row < count()) {
                s.first = std::clamp(s.first, s.row-5, s.row-2);
                if (horizontal) s.column = horizontal > 0;
                if (s.row-2 >= int(prefs.game.pad.size())) s.column = 0;
            }
        }
    }
    bool focus(int i, Rect r) {
        if (s.dialog != Dialog::closed) return false;
        if (moved && over(r)) s.row = i;
        return s.row == i;
    }
    bool activate(int i, Rect r) const {
        return s.dialog == Dialog::closed && ((s.row == i && select) || (click && over(r)));
    }
    bool row(int i, Rect r, const char* title) {
        bool on = focus(i,r);
        fill(r,on ? active : plum);
        if (on) ring(r,lime);
        text(r.x+19,r.cy(),22,paper,title,284);
        return on;
    }
    int adjust(int i, Rect r, const char* title) {
        bool on = row(i,r,title);
        if (!on) return 0;
        if (activate(i,r)) return click && io.MousePos.x < pt(508,0).x ? -1 : 1;
        return horizontal;
    }
    void option(int i, Rect r, const char* title, int& value, int n, const char* const* labels,
                int base = 0, const int* values = nullptr) {
        int delta = adjust(i,r,title);
        int index = 0;
        for (int j=0; j<n; ++j) if ((values ? values[j] : j+base)==value) index = j;
        if (delta) {
            index = (index+delta+n)%n;
            value = values ? values[index] : index+base;
            action = Action::apply;
        }
        ImU32 color = s.row == i ? lime : paper;
        arrow(366,r.cy(),-1,color);
        arrow(686,r.cy(),1,color);
        text(526,r.cy(),21,color,labels[index],288,.5f);
    }
    template<class T>
    void toggle(int i, Rect r, const char* title, T& value) {
        if (adjust(i,r,title)) { value = !value; action = Action::apply; }
        text(615,r.cy(),19,value ? lime : lilac,value ? "On" : "Off",65,1);
        fill({635,r.cy()-12,56,24},value ? lime : edge,12);
        dot(value ? 678.f : 648.f,r.cy(),9,value ? ink : paper);
    }
    void slider(int i, Rect r, const char* title, int& value, int low, int high) {
        bool on = row(i,r,title);
        int v = value;
        Rect track{352,r.cy()-15,258,30};
        bool drag = !first && s.dialog == Dialog::closed &&
                    ImGui::IsMouseDown(ImGuiMouseButton_Left) &&
                    io.MouseClickedPos[0].x >= pt(track.x,0).x &&
                    io.MouseClickedPos[0].x <= pt(track.x+track.w,0).x &&
                    std::abs(io.MouseClickedPos[0].y - pt(0,track.cy()).y) <= 15*scale;
        if (drag) {
            s.row = i;
            float t = std::clamp((io.MousePos.x-pt(track.x,0).x)/(track.w*scale),0.f,1.f);
            v = low + int(std::round(t*(high-low)));
        } else if (on) v = std::clamp(v + horizontal,low,high);
        if (v != value) { value = v; action = Action::apply; }
        float width = track.w * float(value-low)/(high-low);
        fill({track.x,r.cy()-3,track.w,6},edge,3);
        if (width > 0) fill({track.x,r.cy()-3,width,6},lime,3);
        dot(track.x+width,r.cy(),on ? 9.f : 7.f,paper);
        text(690,r.cy(),21,on ? lime : paper,std::to_string(value)+"%",68,1);
    }

    void video() {
        constexpr int values[] = {1,0,2,4};
        constexpr const char* scale_labels[] = {"Window", "1x", "2x", "4x"};
        constexpr const char* filters[] = {"Smooth pixel scaling", "Bilinear", "Nearest"};
        option(0,{28,145,688,56},"Resolution",prefs.game.resolution,4,scale_labels,0,values);
        option(1,{28,211,688,56},"Output filtering",prefs.game.filtering,3,filters);
        toggle(2,{28,277,688,56},"Fullscreen",prefs.fullscreen);
        toggle(3,{28,343,688,56},"Pause when inactive",prefs.pause_inactive);
    }
    void audio() {
        slider(0,{28,145,688,56},"Volume",prefs.game.volume,0,100);
        toggle(1,{28,211,688,56},"Mute",prefs.game.muted);
        Rect card{28,287,688,112};
        fill(card,IM_COL32(37,29,58,255),16);
        icon(1,63,card.cy(),lime);
        std::string level = std::to_string(prefs.game.volume)+"%";
        text(98,326,21,paper,prefs.game.muted ? "Sound is off" : "Game audio");
        text(98,359,18,lilac,prefs.game.muted ? "Unmute to return to "+level+" volume."
                                             : "Adjusts music, sound effects and voices together.",570);
    }
    void about() {
        fill({28,145,688,254},plum,16);
        text(52,182,29,lime,"Scooby-Doo! Classic Creep Capers",620);
        text(52,219,19,paper,"An unofficial native PC port for Windows and Linux.");
        line(52,247,692,247,edge,1);
        text(52,280,19,lilac,"Caper64");
        text(283,280,19,paper,CAPER_VERSION);
        text(52,317,19,lilac,in_game ? "Cartridge" : "Preferred cartridge");
        text(283,317,19,paper,"USA "+prefs.revision);
        text(52,354,19,lilac,"Renderer");
        text(283,354,19,paper,"RT64  /  Vulkan");
    }

    void bindings() {
        constexpr const char* devices[] = {"First available", "Keyboard only", "Controller 1",
                                           "Controller 2", "Controller 3", "Controller 4"};
        option(0,{28,141,688,41},"Controller",prefs.game.device,6,devices,-1);
        slider(1,{28,189,688,41},"Stick dead zone",prefs.game.deadzone,5,40);
        text(42,249,18,lilac,"Action");
        text(359,249,18,lilac,"Keyboard",170,.5f);
        text(572,249,18,lilac,"Gamepad",170,.5f);
        for (int j=0; j<4; ++j) {
            int i = s.first + j;
            float y = 265 + 35.f*j;
            bool fixed = i >= int(prefs.game.pad.size());
            text(42,y+15,19,s.row==i+2 ? lime : paper,action_names[i],189);
            for (int col=0; col<2; ++col) {
                Rect r{256+213.f*col,y,206,31};
                if (col && fixed) {
                    text(r.cx(),r.cy(),17,lilac,"Left stick",178,.5f);
                    continue;
                }
                if (s.dialog == Dialog::closed && moved && over(r)) {
                    s.column = col;
                    s.row = i+2;
                }
                bool on = s.row==i+2 && s.column==col;
                fill(r,on ? active : plum,7);
                if (on) ring(r,lime,7);
                center(r,19,on ? lime : paper,col ? pad_name(prefs.game.pad[i]) : key_name(prefs.game.keys[i]));
                if (on && activate(i+2,r)) s.show(Dialog::binding);
            }
        }
        for (int dir : {-1,1}) {
            Rect r{684,dir < 0 ? 265.f : 370.f,32,31};
            bool enabled = dir<0 ? s.first>0 : s.first<count()-6;
            if (enabled && s.dialog == Dialog::closed && click && over(r)) {
                s.first += dir;
                s.row = dir<0 ? s.first+2 : s.first+5;
                if (s.row >= 16) s.column = 0;
            }
            fill(r,enabled && over(r) ? active : plum,7);
            arrow(r.cx(),r.cy(),dir,enabled ? paper : edge,true);
        }
        fill({698,302,4,62},edge,2);
        fill({698,302.f+46*s.first/(count()-6),4,16},lime,2);
    }

    std::string hint() const {
        if (s.row == count()) return in_game ? "Close the menu and keep playing." : "Return to the launcher.";
        if (s.row == count()+1) return "End this game session and return to the launcher.";
        if (s.tab == 0) {
            constexpr const char* help[] = {
                "Window scales to fit. Choose 1x for the original resolution.",
                "Smooth blends pixel edges. Nearest keeps them sharp.",
                "Switch between fullscreen and windowed play.",
                "Pause the game when you switch to another window."};
            return help[s.row];
        }
        if (s.tab == 1) return s.row ? "Muting keeps your current volume setting."
                                     : "Use left and right or drag the slider to change the volume.";
        if (s.row == 0) return "Keyboard controls remain available with any controller.";
        if (s.row == 1) return "Raise this if the stick moves on its own.";
        return "Select a binding to change, reset or clear it. Scroll for more actions.";
    }

    void footer() {
        for (int i=0; i<(in_game ? 2 : 1); ++i) {
            Rect r{28+350.f*i,471,in_game ? 338.f : 688.f,51};
            bool on = focus(count()+i,r);
            fill(r,on ? lime : plum,13);
            ring(r,on ? lime : edge,13,1);
            center(r,22,on ? ink : paper,i ? "Return to launcher" : in_game ? "Resume" : "Close");
            if (activate(count()+i,r)) {
                if (i) s.show(Dialog::leave);
                else action = Action::resume;
            }
        }
        icon(3,43,434,lilac);
        text(65,434,19,lilac,hint(),650);
        line(28,457,716,457,edge,1);
        constexpr const char* keyboard[] = {"Arrows","Enter","PgUp / PgDn","Esc"};
        constexpr const char* gamepad[] = {"D-pad","A","LB / RB","B"};
        constexpr const char* labels[] = {"Move / adjust", "Select", "Tabs", "Resume"};
        constexpr float x[] = {28,240,374,584};
        constexpr float w[] = {71,60,107,45};
        for (int i=0; i<4; ++i) {
            Rect r{x[i],537,w[i],24};
            fill(r,plum,6);
            center(r,17,paper,s.using_pad ? gamepad[i] : keyboard[i]);
            text(x[i]+w[i]+8,549,17,lilac,i==3 && !in_game ? "Close" : labels[i]);
        }
    }

    int& binding(int i) { return s.column ? prefs.game.pad[i] : prefs.game.keys[i]; }
    int conflicts(int value) {
        if (!value) return -1;
        int length = s.column ? int(prefs.game.pad.size()) : int(prefs.game.keys.size());
        for (int i=0; i<length; ++i)
            if (i != s.row-2 && binding(i)==value) return i;
        return -1;
    }
    void assign(int value) {
        int& current = binding(s.row-2);
        if (current == value) { s.show(Dialog::closed); return; }
        if (conflicts(value) >= 0 && s.dialog != Dialog::conflict) {
            s.candidate = value;
            s.show(Dialog::conflict);
            return;
        }
        current = value;
        action = Action::apply;
        s.show(Dialog::closed);
    }

    void capture() {
        const double now = ImGui::GetTime();
        bool neutral = input.buttons == 0 && std::none_of(input.keys.begin(),input.keys.end(),
                                                        [](bool down) { return down; });
        if (now >= s.deadline || input.keys[27] || pressed(ImGuiKey_Escape)) {
            s.show(Dialog::closed);
            return;
        }
        // Wait for the Enter/A press that opened the prompt to be released.
        // A short B press can itself be assigned, while holding B cancels.
        constexpr uint32_t b_mask = 1u << 13;
        if (!s.ready) s.ready = neutral;
        else if (input.buttons & b_mask) {
            if (!s.held_b) s.held_b = now;
            if (now - s.held_b >= .65) s.show(Dialog::closed);
        } else if (s.held_b) {
            if (s.column) assign(14);
            else s.show(Dialog::closed);
        } else if (s.column) {
            for (int i=0; i<22; ++i) {
                if (input.buttons & (1u << i)) { assign(i+1); break; }
            }
        } else {
            for (int k=1; k<256; ++k) {
                if (k != 121 && k != 122 && input.keys[k]) { assign(k); break; }
            }
        }
        if (s.dialog != Dialog::listen) return;
        text(372,222,27,paper,s.ready ? (s.column ? "Press a controller button" : "Press a key")
                                    : "Release all buttons and keys",478,.5f);
        text(372,266,19,lilac,std::string("Binding for ")+action_names[s.row-2],480,.5f);
        float progress = float((s.deadline-now)/12);
        fill({162,301,420,5},edge,3);
        fill({162,301,420*progress,5},lime,3);
        text(372,337,18,lilac,"Esc or hold B to cancel",450,.5f);
        Rect cancel{300,365,144,40};
        fill(cancel,over(cancel) ? active : plum);
        center(cancel,19,paper,"Cancel");
        if (click && over(cancel)) s.show(Dialog::closed);
    }

    void dialog() {
        dim(IM_COL32(9,5,20,181));
        Rect box{102,148,540,286};
        fill(box,ink,21);
        ring(box,edge,21);
        if (s.dialog == Dialog::listen) { capture(); return; }
        if (back) { s.show(Dialog::closed); return; }
        const bool quit = s.dialog == Dialog::leave;
        const bool conflict = s.dialog == Dialog::conflict;
        std::string title, body;
        const char* options[4] = {"Change", "Default", "Clear", "Cancel"};
        if (quit) {
            title = "Return to the launcher?";
            body = "Any progress since your last in-game save will be lost.";
            options[0] = "Keep playing";
            options[1] = "Return to launcher";
        } else if (conflict) {
            title = "Already in use";
            int other = conflicts(s.candidate);
            if (other < 0) { assign(s.candidate); return; }
            body = (s.column ? pad_name(s.candidate) : key_name(s.candidate)) +
                   " is assigned to " + action_names[other] + ".";
            options[0] = "Cancel";
            options[1] = "Swap";
            options[2] = "Use both";
            options[3] = "Replace";
        } else {
            title = std::string(s.column ? "Gamepad" : "Keyboard")+"  /  "+action_names[s.row-2];
            int value = binding(s.row-2);
            body = "Current binding   "+(s.column ? pad_name(value) : key_name(value));
        }
        text(372,196,28,paper,title,492,.5f);
        text(372,237,19,lilac,body,492,.5f);
        const int n = quit ? 2 : 4;
        int delta = horizontal + vertical * (quit ? 1 : 2);
        s.choice = (s.choice + n + delta) % n;
        int picked = -1;
        for (int i=0; i<n; ++i) {
            Rect r{126.f+251*(i%2), (quit ? 293.f : 270.f)+58*(i/2), 241,48};
            if (moved && over(r)) s.choice = i;
            bool on = s.choice == i;
            bool warning = (quit && i==1) || (conflict && i==3) || (!quit && !conflict && i==2);
            fill(r,on ? (warning ? peach : lime) : plum);
            center(r,20,on ? ink : warning ? peach : paper,options[i]);
            if (click && over(r)) picked = i;
        }
        text(372,405,17,lilac,"Esc / B   Cancel",430,.5f);
        if (select) picked = s.choice;
        if (picked < 0) return;
        if (quit) {
            action = picked ? Action::quit : Action::resume;
            s.show(Dialog::closed);
        } else if (conflict) {
            if (!picked) { s.show(Dialog::closed); return; }
            if (picked == 1) binding(conflicts(s.candidate)) = binding(s.row-2);
            if (picked == 3) {
                for (int i=conflicts(s.candidate); i>=0; i=conflicts(s.candidate)) binding(i) = 0;
            }
            assign(s.candidate);
        } else if (picked == 0) {
            s.show(Dialog::listen);
            s.deadline = ImGui::GetTime()+12;
        } else if (picked == 1) {
            const Settings defaults;
            assign(s.column ? defaults.pad[s.row-2] : defaults.keys[s.row-2]);
        } else if (picked == 2) assign(0);
        else s.show(Dialog::closed);
    }

    Action run() {
        if (scale <= 0) return Action::none;
        controls();
        const bool modal = s.dialog != Dialog::closed;
        if (!modal) navigate();
        if (action == Action::resume) return action;
        heading(in_game);
        tabs();
        switch (s.tab) {
            case 0: video(); break;
            case 1: audio(); break;
            case 2: bindings(); break;
            case 3: about(); break;
        }
        footer();
        if (modal) dialog();
        return action;
    }
};
} // namespace detail

inline void raw_input(const std::array<bool,256>& keys, uint32_t buttons) {
    detail::input = {keys,buttons};
}
inline bool capturing() { return detail::selection.dialog != detail::Dialog::closed; }
inline Action draw(scooby::launcher::Preferences& editing, bool first_frame, bool in_game = true) {
    return detail::Panel(editing,first_frame,in_game).run();
}
} // namespace caper::menu
