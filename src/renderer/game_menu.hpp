#pragma once

#include "imgui/imgui.h"
#include "scooby/preferences.hpp"
#include "scooby/display_sizes.hpp"
#include "scooby/enhancements.hpp"
#include "scooby/ui_text.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace caper::menu {
inline uint32_t available_languages=1;
inline std::vector<int> display_sizes{0};
enum class Action { none, apply, reconnect, resume, quit, keep_display, revert_display };

namespace detail {
using scooby::frontend::action_names;
using scooby::ui::tr;
using scooby::ui::format;
using scooby::frontend::Settings;
using scooby::launcher::Preferences;

enum class Dialog { closed, leave, binding, listen, conflict, classic, display };
struct Input {
    std::array<bool, 256> keys{};
    uint32_t buttons = 0;
    bool connected = false;
};
struct Selection {
    int tab = 0, row = 0, first = 0, column = 0;
    Dialog dialog = Dialog::closed;
    int choice = 0, candidate = 0;
    double deadline = 0, held_b = 0;
    bool ready = false, using_pad = false;
    scooby::frontend::PadFamily family = scooby::frontend::PadFamily::none;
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
        default: return tr("Key") + " " + std::to_string(key);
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
    // Keep text and hit targets the same height across widescreen and 4:3.
    // The bars reach the screen edges, even beyond the content on ultrawide.
    float scale = (std::min)(io.DisplaySize.x / 960.f, io.DisplaySize.y / 720.f);
    float width = scale > 0 ? (std::min)(1380.f, io.DisplaySize.x / scale) : 960.f;
    float ox = origin.x + (io.DisplaySize.x - width * scale) * .5f;
    float oy = origin.y + (io.DisplaySize.y - 720 * scale) * .5f;
    float margin = width * .023f, split = width * .586f;
    float left = margin+22, span = split-left-22;
    Rect entry(float top, float height = 60) const { return {left,top,span,height}; }
    Rect well(Rect r) const { return {r.x+r.w*.49f,r.y+5,r.w*.51f-5,r.h-10}; }
    static float measure(const std::string& value, float size) {
        return ImGui::GetFont()->CalcTextSizeA(size,1e5f,0,value.c_str()).x;
    }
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
    void ring(Rect r, ImU32 color, float radius = 10, float stroke = 2) const {
        list->AddRect(pt(r.x, r.y), pt(r.x+r.w, r.y+r.h), color, radius*scale, 0, stroke*scale);
    }
    void line(float x, float y, float x2, float y2, ImU32 color, float stroke = 2) const {
        list->AddLine(pt(x, y), pt(x2, y2), color, stroke*scale);
    }
    void dot(float x, float y, float radius, ImU32 color) const {
        list->AddCircleFilled(pt(x, y), radius*scale, color);
    }
    void text(float x, float y, float size, ImU32 color, const std::string& source,
              float limit = 680, float align = 0, bool literal = false) const {
        const auto s = literal ? source : tr(source);
        auto* font = ImGui::GetFont();
        auto text_width = font->CalcTextSizeA(size, 1e5f, 0, s.c_str()).x;
        if (text_width > limit) {
            size *= limit / text_width;
            text_width = limit;
        }
        const ImVec2 at = pt(x - text_width*align, y - size*.5f);
        list->AddText(font, size*scale, at, color, s.c_str());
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
    void moon(float x, float y) const {
        dot(x,y,19,IM_COL32(241,250,175,255));
        dot(x-6,y-8,4,IM_COL32(220,231,151,255));
        dot(x+7,y-3,2.5f,IM_COL32(220,231,151,255));
        auto cloud = [&](float cx, float cy, float k, ImU32 tint) {
            dot(cx-9*k,cy-4*k,5*k,tint);
            dot(cx-1*k,cy-7*k,8*k,tint);
            dot(cx+8*k,cy-4*k,5*k,tint);
            fill({cx-18*k,cy-5*k,36*k,6*k},tint,3*k);
        };
        cloud(x+11,y+5,.9f,IM_COL32(156,141,209,255));
        cloud(x-8,y+15,1.08f,IM_COL32(218,212,252,255));
    }
    void heading(bool in_game) const {
        dim(IM_COL32(8,5,18,121));
        auto bar = [&](float y, float y2) {
            list->AddRectFilled({origin.x,y},{origin.x+io.DisplaySize.x,y2},ink);
        };
        bar(origin.y,pt(0,70).y);
        bar(pt(0,656).y,origin.y+io.DisplaySize.y);
        fill({margin,70,split-margin,586},IM_COL32(17,12,31,210),0);
        line(margin,70,margin,656,edge,1);
        line(split,70,split,656,edge,1);
        line(1,70,width-1,70,edge,1);
        line(1,656,width-1,656,edge,1);
        moon(margin+26,34);
        float brand = width < 1140 ? 28.f : 34.f;
        text(margin+60,34,brand,paper,"Caper");
        text(margin+61+measure("Caper",brand),34,brand,lime,"64");
        const auto status = tr(in_game ? "Paused" : "Launcher");
        const float label = (std::min)(85.f, measure(status,22));
        if (in_game) {
            const auto pause = width - margin - label - 23;
            for (float x : {pause, pause+7}) fill({x,27,4,16},lime,1);
        }
        text(width-margin,35,22,in_game ? lime : lilac,status,85,1);
    }
};

struct Panel : Canvas {
    Preferences& prefs;
    Selection& s;
    const bool in_game;
    bool first, click, moved, select = false, back = false;
    int horizontal = 0, vertical = 0, display_seconds = 0;
    Action action = Action::none;
    Panel(Preferences& p, bool opening, bool playing, bool opened_by_pad)
        : prefs(p), s(selection), in_game(playing), first(opening) {
        if (first) {
            s = Selection{};
            s.using_pad = opened_by_pad || (input.buttons & 0x30) == 0x30;
        }
        click = !first && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
        moved = !first && (click || io.MouseDelta.x != 0 || io.MouseDelta.y != 0);
    }

    static constexpr int binding_start = 4;
    int binding_index() const { return s.row-binding_start; }
    int count() const {
        const int counts[] = {prefs.window_mode()==1?4:5, 2, binding_start + int(scooby::frontend::action_count),
                              int(scooby::frontend::enhancement_labels.size()), 0};
        return counts[s.tab];
    }
    bool pressed(ImGuiKey key, bool repeat = false) {
        if (first || !ImGui::IsKeyPressed(key,repeat)) return false;
        s.using_pad = key >= ImGuiKey_GamepadStart && key <= ImGuiKey_GamepadRStickDown;
        return true;
    }
    void controls() {
        if (moved) s.using_pad = false;
        const auto confirm = prefs.game.reverse_ab ? ImGuiKey_GamepadFaceRight : ImGuiKey_GamepadFaceDown;
        const auto cancel = prefs.game.reverse_ab ? ImGuiKey_GamepadFaceDown : ImGuiKey_GamepadFaceRight;
        select = pressed(ImGuiKey_Enter) || pressed(ImGuiKey_Space) || pressed(confirm);
        back = pressed(ImGuiKey_Escape) || pressed(cancel);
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
        s.tab = (i + 5) % 5;
        s.row = s.first = s.column = 0;
    }
    void tabs() {
        constexpr const char* names[] = {"Video", "Audio", "Controls", "Enhancements", "About"};
        const float total = (std::min)(804.f, width-(width<1140 ? 484.f : 526.f));
        const float start = width*.5f - total*.5f+24;
        const float widths[] = {.158f,.158f,.203f,.311f,.17f};
        const bool open = s.dialog == Dialog::closed;
        for (int dir : {-1,1}) {
            Rect button{width*.5f+24+dir*(.5f*total+39)-26,17,52,36};
            bool hover = open && over(button);
            bool held = open && ImGui::IsKeyDown(dir < 0 ? ImGuiKey_GamepadL1 : ImGuiKey_GamepadR1);
            if (hover && click) switch_tab(s.tab+dir);
            fill(button,hover || held ? paper : lime,8);
            const auto label=scooby::frontend::pad_icon(prefs.game,dir<0 ? 9 : 10);
            center(button,22,ink,label ? label : dir < 0 ? "LB" : "RB");
        }
        float x=start;
        for (int i=0; i<5; ++i) {
            const float tab_width=widths[i]*total;
            Rect r{x+2,7,tab_width-4,63};
            x+=tab_width;
            bool hover = open && over(r);
            if (hover && click) switch_tab(i);
            bool on = s.tab == i;
            if (on || hover) fill(r,on ? active : plum,8);
            if (on) fill({r.x+6,66,r.w-12,4},lime,2);
            text(r.cx(),35,25,on || hover ? paper : lilac,names[i],r.w-10,.5f);
        }
    }
    static constexpr int visible_bindings = 4;
    void navigate() {
        if (back) { action = Action::resume; return; }
        if (pressed(ImGuiKey_PageDown) || pressed(ImGuiKey_GamepadR1)) switch_tab(s.tab + 1);
        if (pressed(ImGuiKey_PageUp) || pressed(ImGuiKey_GamepadL1)) switch_tab(s.tab - 1);
        int total = count() + (in_game ? 2 : 1);
        if (vertical) s.row = (s.row + total + vertical) % total;
        if (in_game && s.row >= count() && horizontal) s.row = count() + (horizontal > 0);
        if(s.tab==3 && io.MouseWheel!=0 && !first)
            s.row=std::clamp(s.row+(io.MouseWheel<0?1:-1),0,count()-1);
        if (s.tab != 2) return;
        if (io.MouseWheel != 0 && !first) {
            s.first = std::clamp(s.first + (io.MouseWheel < 0 ? 1 : -1),0,count()-binding_start-visible_bindings);
            s.row = std::clamp(s.row,s.first+binding_start,s.first+binding_start+visible_bindings-1);
        }
        if (s.row >= binding_start && s.row < count()) {
            s.first = std::clamp(s.first,binding_index()+1-visible_bindings,binding_index());
            if (horizontal) s.column = horizontal > 0;
            if (binding_index() >= int(prefs.game.pad.size())) s.column = 0;
        }
    }
    bool focus(int i, Rect r) {
        if (s.dialog == Dialog::closed && moved && over(r)) s.row = i;
        return s.row == i;
    }
    bool activate(int i, Rect r) const {
        return s.dialog == Dialog::closed && ((s.row == i && select) || (click && over(r)));
    }

    struct Help { std::string title, body, note; bool warning=false; };
    Help help;
    void group(float y, const char* title) {
        text(left+2,y,24,lime,title,span-32);
        line(left+(std::min)(span-32,measure(tr(title),24))+18,y,left+span,y,edge,1);
    }
    void highlight(Rect r, bool on) {
        fill(r,on ? active : IM_COL32(44,35,67,219),8);
        ring(r,on ? IM_COL32(140,117,183,255) : IM_COL32(74,61,99,190),8,1);
        if (on) fill({r.x,r.y+3,5,r.h-6},lime,3);
    }
    bool row(int i, Rect r, const char* title) {
        bool on = focus(i,r);
        highlight(r,on);
        text(r.x+18,r.cy(),22,on ? paper : lilac,title,well(r).x-r.x-26);
        return on;
    }
    int adjust(int i, Rect r) const {
        if(s.dialog!=Dialog::closed) return 0;
        if (activate(i,r)) return click && over(well(r)) && io.MousePos.x < pt(well(r).cx(),0).x ? -1 : 1;
        return horizontal;
    }
    void option(int i, Rect r, const char* title, int& value, int n, const char* const* labels,
                int base = 0, const int* values = nullptr) {
        bool on = row(i,r,title);
        int delta = on ? adjust(i,r) : 0;
        int index = 0;
        for (int j=0; j<n; ++j) if ((values ? values[j] : j+base)==value) index = j;
        if (delta && n > 1) {
            index = (index+delta+n)%n;
            value = values ? values[index] : index+base;
            action = Action::apply;
        }
        auto box = well(r);
        fill(box,on ? lime : ink,6);
        arrow(box.x+17,r.cy(),-1,on ? ink : lilac);
        arrow(box.x+box.w-17,r.cy(),1,on ? ink : lilac);
        text(box.cx(),r.cy(),22,on ? ink : paper,labels[index],box.w-52,.5f);
    }
    template<class T>
    void toggle(int i, Rect r, const char* title, T& value) {
        bool on = row(i,r,title);
        if (on && s.dialog == Dialog::closed) {
            // Holding a direction must settle on that side of the switch.
            // Only a confirm press or a click on the label toggles it.
            const bool next = click && over(well(r)) ? io.MousePos.x >= pt(well(r).cx(),0).x :
                              activate(i,r) ? !value : horizontal ? horizontal > 0 : bool(value);
            if (next != bool(value)) {
                value = next;
                action = Action::apply;
            }
        }
        auto box = well(r);
        fill(box,ink,6);
        for (int j=0; j<2; ++j) {
            Rect part{box.x+j*box.w*.5f,box.y,box.w*.5f,box.h};
            bool chosen = int(value)==j;
            if (chosen) fill(part,on ? lime : active,6);
            center(part,22,chosen ? (on ? ink : paper) : lilac,j ? "On" : "Off");
        }
    }
    void slider(int i, Rect r, const char* title, int& value, int low, int high) {
        bool on = row(i,r,title);
        auto box = well(r);
        Rect track{box.x+18,box.cy()-17,box.w-100,34};
        int v = value;
        bool drag = !first && s.dialog == Dialog::closed && ImGui::IsMouseDown(ImGuiMouseButton_Left) &&
                    io.MouseClickedPos[0].x >= pt(track.x-8,0).x &&
                    io.MouseClickedPos[0].x <= pt(track.x+track.w+8,0).x &&
                    std::abs(io.MouseClickedPos[0].y - pt(0,track.cy()).y) <= 17*scale;
        if (drag) {
            s.row = i;
            float t = std::clamp((io.MousePos.x-pt(track.x,0).x)/(track.w*scale),0.f,1.f);
            v = low + int(std::round(t*(high-low)));
        } else if (on && s.dialog==Dialog::closed) v = std::clamp(v + horizontal,low,high);
        if (v != value) { value = v; action = Action::apply; }
        float length = track.w * float(value-low)/(high-low);
        fill(box,ink,6);
        if (on) ring(box,lime,6,1.5f);
        fill({track.x,r.cy()-3,track.w,6},edge,3);
        if (length > 0) fill({track.x,r.cy()-3,length,6},on ? lime : lilac,3);
        dot(track.x+length,r.cy(),on ? 9.f : 7.f,paper);
        text(box.x+box.w-13,r.cy(),21,on ? lime : paper,std::to_string(value)+"%",62,1);
    }

    void enhancements() {
        using namespace scooby::frontend;
        auto& game=prefs.game;
        const auto& labels=enhancement_labels;
        group(96,"Picture and language");
        int ids[language_codes.size()]{};
        const char* names[language_codes.size()]{};
        int n=0;
        for(int i=0;i<int(language_codes.size());++i) {
            if(!(available_languages & (1u<<i)))continue;
            ids[n]=i;names[n++]=language_names[i];
        }
        option(0,entry(115,44),labels[0],game.language,n,names,0,ids);
        option(1,entry(165,44),labels[1],game.aspect,int(aspect_labels.size()),aspect_labels.data());
        option(2,entry(215,44),labels[2],game.refresh,refresh_choice_count(game),
               scooby::frontend::refresh_labels.data(),0,refresh_rates.data());
        option(3,entry(265,44),labels[3],game.upscaler,int(upscaler_labels.size()),upscaler_labels.data());
        group(333,"Controller and saves");
        toggle(4,entry(351,41),labels[4],game.backups);
        toggle(5,entry(396,41),labels[5],game.auto_profiles);
        toggle(6,entry(441,41),labels[6],game.pad_icons);
        slider(7,entry(486,41),labels[7],game.rumble,0,100);
        const auto reset=entry(531,41);
        const bool on=focus(8,reset);
        highlight(reset,on);
        center(reset,21,on ? lime : paper,labels[8]);
        if(activate(8,reset))s.show(Dialog::classic);
        switch(s.row) {
        case 0: help={labels[0],"Change the launcher, menus and game text together. Voices stay in English.",
            n>1 ? "Continue playing in the new language without restarting." : "Only English is installed."};break;
        case 1: help={labels[1],"Show a wider view of the world while keeping the original proportions.",
            aspect_warning,true};break;
        case 2:
            if(game.refresh==dlss_frame_generation)
                help={scooby::frontend::refresh_labels.back(),"NVIDIA DLSS adds one frame between rendered frames. Game speed stays the same.",
                    frame_generation_hint()};
            else
                help={labels[2],"Smooth movement by drawing extra frames between game updates.",
                    "The game runs at its original speed. Your display limits the frame rate."};
            break;
        case 3: help={labels[3],"Reconstruct a sharper picture when the render resolution is lower than the output size.",
            "Keep this off to use the filter in Video."};break;
        case 4: help={labels[4],"Keep the last ten Controller Pak versions when you save. Each copy contains all three files.",
            "Restore a backup in the launcher after closing the game."};break;
        case 5: help={labels[5],"Remember bindings, button order, stick settings and vibration for each controller family.",
            family_name(game)};break;
        case 6: help={labels[6],"Use the connected controller’s button names and symbols in Caper64 menus.",
            "The original game still uses N64 buttons."};break;
        case 7: help={labels[7],"Feel a pulse when courage changes. Adjust the strength from zero to full.",
            "Requires a controller with vibration support."};break;
        case 8: help={labels[8],"Turn off enhancements and return to English.",
            "Your saves, backups and custom bindings are kept."};break;
        }
    }

    void video() {
        constexpr int values[] = {1,0,2,4};
        constexpr const char* scales[] = {"Window", "1x", "2x", "4x"};
        constexpr const char* filters[] = {"Smooth pixel scaling", "Bilinear", "Nearest"};
        group(106,"Resolution and scaling");
        option(0,entry(137),"Resolution",prefs.game.resolution,4,scales,0,values);
        option(1,entry(209),"Output filtering",prefs.game.filtering,3,filters);
        group(286,"DISPLAY");
        int mode=prefs.window_mode();
        option(2,entry(311),"Window mode",mode,3,scooby::frontend::window_labels.data());
        if(mode!=prefs.window_mode()) { prefs.window_mode(mode);prefs.display_fallback=false; }
        if(mode!=1) {
            using namespace scooby::frontend;
            auto& w=mode==2?prefs.display_width:prefs.width;
            auto& h=mode==2?prefs.display_height:prefs.height;
            const auto choices=mode==2 ? display_sizes : window_sizes(w,h);
            std::vector<std::string> names;
            std::vector<const char*> labels;
            for(auto size:choices) names.push_back(size_label(size));
            for(const auto& name:names)labels.push_back(name.c_str());
            int size=dimensions(w,h);
            option(3,entry(383),mode==2 ? "Display resolution" : "Window size",size,
                   int(choices.size()),labels.data(),0,choices.data());
            w=size>>16;h=size&65535;
        }
        toggle(mode==1 ? 3 : 4,entry(mode==1 ? 383.f : 455.f),"Pause when inactive",prefs.pause_inactive);
        if (s.row == 0) {
            int scale_factor = prefs.game.resolution;
            help = {"Resolution","Choose how much detail to draw before fitting the picture to your screen. Higher settings put more load on the GPU.",
                    scale_factor == 1 ? "Window adjusts the scale automatically as you resize." :
                    scale_factor == 0 ? "1x renders at the original game resolution." :
                    format("{0}x scales both dimensions of the original picture.",std::to_string(scale_factor))};
        } else if (s.row == 1) {
            constexpr const char* notes[] = {"Smooth pixel scaling softens the edges of pixels while keeping the picture crisp.",
                "Bilinear blends neighboring pixels for a softer picture.",
                "Nearest keeps the edges of each pixel sharp."};
            help = {"Output filtering","Choose how the final picture looks when it stretches to fit the window.",
                    notes[prefs.game.filtering]};
        } else if (s.row == 2) {
            help = {"Window mode","Windowed is resizable. Borderless uses the desktop. Fullscreen can switch the display resolution.",
                prefs.display_fallback && mode==1 ? "That mode is unavailable. The game is using borderless fullscreen." :
                prefs.display_fallback ? "That display mode is unavailable. The previous resolution was kept." :
                "F11 switches between a window and your last fullscreen mode."};
        } else if (s.row == 3 && mode!=1) {
            if(mode==2)help={"Display resolution","Choose a fullscreen resolution supported by this monitor.",
                "Desktop keeps the current display resolution."};
            else help={"Window size","Choose the size of the game window. You can also drag its edges.",
                "Render resolution and aspect ratio are separate settings."};
        } else if (s.row == (mode==1 ? 3 : 4)) {
            help = {"Pause when inactive","Automatically pause when you switch to another window.",
                    prefs.pause_inactive ? "The game will wait while you use other apps." :
                                           "You can keep playing with your controller after switching apps."};
        }
    }
    void audio() {
        group(106,"Game audio");
        slider(0,entry(137),"Volume",prefs.game.volume,0,100);
        toggle(1,entry(209),"Mute",prefs.game.muted);
        const auto level = std::to_string(prefs.game.volume)+"%";
        if (s.row == 0)
            help = {"Volume","Adjust music, voices and sound effects together. Hold left or right to keep adjusting.",
                    prefs.game.muted ? "Sound is muted. Turn off Mute to hear your changes." :
                                       format("Game volume is set to {0}.",level)};
        if (s.row == 1)
            help = {"Mute","Silence the game without changing the volume slider.",
                    prefs.game.muted ? format("Turn this off to restore sound at {0}.",level) :
                                       format("Your current volume of {0} will be kept.",level)};
    }
    void about() {
        group(106,"Game information");
        text(left+2,161,30,paper,"Scooby-Doo! Classic Creep Capers",span-4);
        text(left+2,201,21,lilac,"An unofficial native PC port for Windows and Linux.",span-4);
        auto info = [&](float y, const char* label, const std::string& value) {
            Rect r = entry(y);
            highlight(r,false);
            text(left+18,r.cy(),22,lilac,label,span*.5f);
            text(left+span-18,r.cy(),22,paper,value,span*.4f,1);
        };
        info(259,"Caper64",CAPER_VERSION);
        info(331,in_game ? "Cartridge" : "Preferred cartridge","USA "+prefs.revision);
        info(403,"Renderer","RT64  /  Vulkan");
    }

    void bindings() {
        const std::string ports[] = {format("Controller {0}","1"), format("Controller {0}","2"),
                                     format("Controller {0}","3"), format("Controller {0}","4")};
        const char* devices[] = {"First available", "Keyboard only", ports[0].c_str(),
                                  ports[1].c_str(), ports[2].c_str(), ports[3].c_str()};
        group(100,"Input");
        const bool can_reconnect = in_game && prefs.game.device != 0;
        if (can_reconnect && s.dialog == Dialog::closed && s.row == 0 && select) {
            select = false;
            horizontal = 0;
            action = Action::reconnect;
        }
        const auto title = !can_reconnect ? "Controller" :
            input.connected ? "Controller connected" : "Controller disconnected";
        option(0,entry(119,41),title,prefs.game.device,6,devices,-1);
        slider(1,entry(166,41),"Stick dead zone",prefs.game.deadzone,5,40);
        slider(2,entry(213,41),"Stick sensitivity",prefs.game.sensitivity,50,150);
        toggle(3,entry(260,41),"Reverse A/B labels",prefs.game.reverse_ab);
        if (s.row == 0) {
            help = {"Controller","Use left or right to choose a controller. The keyboard stays active.",
                    can_reconnect ? "Press Enter or A to reconnect the controller without leaving the game." :
                    prefs.game.device == -1 ? "Use the first connected controller." :
                    prefs.game.device == 0 ? "Only keyboard input reaches the game." :
                    format("{0} is selected for play.",devices[prefs.game.device+1])};
        } else if (s.row == 1) {
            help = {"Stick dead zone","Ignore small movements near the center of the stick. Increase this if you move without touching the stick.",
                    "A smaller dead zone picks up lighter movements."};
        } else if (s.row == 2) {
            help = {"Stick sensitivity","Adjust how the left stick responds near the center. Full tilt and keyboard movement stay the same.",
                    "100% matches the original response."};
        } else if (s.row == 3) {
            help = {"Reverse A/B labels","Turn this on if your controller reports the button marked A as B. It swaps the labels and the confirm and back buttons in Caper64.",
                    "Your gameplay bindings stay the same. Use left or right to change this setting."};
        }
        constexpr int last = int(scooby::frontend::action_count)-visible_bindings;
        const float area = span-38, cell = area*.31f;
        text(left+14,322,21,lime,"N64 action",area-2*cell-20);
        text(left+area-1.5f*cell,322,20,lilac,"Keyboard",cell-6,.5f);
        text(left+area-.5f*cell,322,20,lilac,"Gamepad",cell-6,.5f);
        for (int dir : {-1,1}) {
            Rect r{left+area+6,dir < 0 ? 347.f : 525.f,32,34};
            bool enabled = dir<0 ? s.first>0 : s.first<last;
            if (enabled && s.dialog==Dialog::closed && click && over(r)) {
                s.first += dir;
                s.row = s.first+binding_start+(dir<0 ? 0 : visible_bindings-1);
            }
            fill(r,enabled && over(r) ? active : plum,6);
            arrow(r.cx(),r.cy(),dir,enabled ? paper : edge,true);
        }
        fill({left+area+20,389,4,128},edge,2);
        fill({left+area+20,389.f+80*s.first/last,4,48},lime,2);
        for (int j=0; j<visible_bindings; ++j) {
            int i = s.first+j;
            Rect line_rect{left,347.f+55*j,area,47};
            bool fixed = i >= int(prefs.game.pad.size());
            bool selected = focus(i+binding_start,line_rect);
            if (selected && fixed) s.column = 0;
            highlight(line_rect,selected);
            text(left+14,line_rect.cy(),21,selected ? paper : lilac,action_names[i],area-2*cell-20);
            for (int col=0; col<2; ++col) {
                Rect r{left+area-(2-col)*cell+3,line_rect.y+4,cell-7,line_rect.h-8};
                if (col && fixed) {
                    center(r,19,lilac,"Left stick");
                    continue;
                }
                if (s.dialog==Dialog::closed && moved && over(r)) s.column = col;
                bool on = selected && s.column==col;
                fill(r,on ? lime : ink,6);
                auto name = col ? pad_label(prefs.game.pad[i]) : key_name(prefs.game.keys[i]);
                center(r,20,on ? ink : paper,name);
                if (!on) continue;
                const auto action_name = tr(action_names[i]);
                const auto device = tr(col ? "Gamepad" : "Keyboard");
                const auto body = name == "Unbound" ? tr("No binding is set for this input.") :
                    format("{0} sends the N64 {1} input to the game.",tr(name),action_name);
                help = {device+"  /  "+action_name,body+" "+tr("Select to change, reset or clear this binding."),
                        fixed ? "The gamepad always uses the left stick for movement." :
                                "Move left or right to switch between keyboard and gamepad."};
                if (activate(i+binding_start,r)) s.show(Dialog::binding);
            }
        }
    }
    void description() {
        // Wrap in design units so the same help copy fits a 4:3 window and a TV.
        const float x = split+margin, w = width-margin-x;
        float size = 22;
        auto wrap = [&](const std::string& body, float limit) {
            auto* font = ImGui::GetFont();
            std::vector<std::string> lines;
            auto pos = body.c_str();
            const auto end = pos + body.size();
            while (pos < end) {
                // ImGui measures UTF-8 code points and can split a line even
                // when the language has no spaces between words.
                const char* next = pos;
                if (scooby::ui::language() == 1 || scooby::ui::language() == 6)
                    font->CalcTextSizeA(size, limit, 0, pos, end, &next);
                else
                    next = font->CalcWordWrapPositionA(size / font->FontSize, pos, end, limit);
                if (next <= pos) ++next;
                while (next < end && (*next & 0xc0) == 0x80) ++next;
                if (next < end) {
                    const std::string_view tail(next, end-next);
                    // Keep closing punctuation with the preceding character.
                    for (auto mark : {"。","、","，","！","？","）","」","：","；"}) {
                        if (tail.substr(0,3) == mark) { next += 3; break; }
                    }
                }
                auto last = next;
                while (last > pos && last[-1]==' ') --last;
                if (last > pos) lines.emplace_back(pos,last);
                pos = next;
                while (pos < end && *pos==' ') ++pos;
            }
            return lines;
        };
        const auto body = tr(help.body), note_text = tr(help.note);
        auto lines = wrap(body,w-52), notes = wrap(note_text,w-70);
        while (size > 17 && (size+6)*(lines.size()+notes.size()) > 402) {
            size -= 1;
            lines = wrap(body,w-52);
            notes = wrap(note_text,w-70);
        }
        const float leading = size+6;
        const float h = 142.f+leading*(lines.size()+notes.size());
        const float y = 363.f-h*.5f;
        Rect card{x,y,w,h};
        fill({x+2,y+6,w,h},IM_COL32(6,3,14,88),12);
        fill(card,IM_COL32(28,22,44,243),12);
        ring(card,IM_COL32(100,83,132,255),12,1.5f);
        text(x+26,y+42,29,paper,help.title,w-52);
        float cy = y+90;
        for (const auto& line_text : lines) {
            text(x+26,cy,size,paper,line_text,w-52,0,true);
            cy += leading;
        }
        cy += 26;
        if (!notes.empty()) fill({x+26,cy-10,4,leading*notes.size()-8},help.warning ? peach : lime,2);
        for (const auto& note : notes) {
            text(x+43,cy,size,help.warning ? peach : lilac,note,w-70,0,true);
            cy += leading;
        }
    }

    void footer(bool save_failed) {
        line(left,581,left+span,581,edge,1);
        for (int i=0; i<(in_game ? 2 : 1); ++i) {
            Rect r{left+i*(span+12)*.5f,595,in_game ? (span-12)*.5f : span,47};
            bool on = focus(count()+i,r);
            fill(r,on ? lime : plum,8);
            ring(r,on ? lime : edge,8,1);
            center(r,22,on ? ink : paper,i ? "Return to launcher" : in_game ? "Resume" : "Close");
            if (on) {
                if (i) help = {"Return to launcher","End this session and go back to the launcher.",
                    "Save in the game first. Progress since your last save will be lost."};
                else if (in_game) help = {"Resume","Close this menu and pick up where you left off.",
                    "Use Back + Start or Esc to open this menu again."};
                else help = {"Close","Return to the launcher with your current settings.",
                    "Use Back + Start to open this menu while playing."};
            }
            if (activate(count()+i,r)) {
                if (i) s.show(Dialog::leave);
                else action = Action::resume;
            }
        }
        if(save_failed)help.note="Settings could not be saved. Retrying...";
        description();

        // Keep the button map in fixed positions while moving between rows.
        const bool pad = s.using_pad;
        const bool mapping = s.tab==2 && s.row>=binding_start && s.row<count();
        const bool slider_row = (s.tab==2 && (s.row==1 || s.row==2)) || (s.tab==1 && !s.row) || (s.tab==3 && s.row==7);
        const float step = (width-2*margin)*.2f;
        auto hint = [&](int i, const char* label, const char* key, float key_width) {
            float label_width = (std::min)(step-key_width-20,measure(tr(label),21));
            float start = margin+step*(i+.5f)-(label_width+10+key_width)*.5f;
            text(start,688,21,lilac,label,label_width);
            Rect cap{start+label_width+10,671,key_width,34};
            if (i<2) {
                for (int dir : {-1,1}) {
                    Rect half{cap.x+(dir>0 ? 36.f : 0.f),cap.y,32,34};
                    fill(half,paper,7);
                    arrow(half.cx(),half.cy(),dir,ink,i==0);
                }
            } else {
                fill(cap,i==3 && pad ? lime : paper,7);
                center(cap,20,ink,key);
            }
        };
        hint(0,"Move","",68);
        if (s.row<count() || in_game) hint(1,mapping ? "Column" : s.row>=count() ? "Choose" : "Adjust","",68);
        const bool reconnect = in_game && s.tab==2 && s.row==0 && prefs.game.device!=0;
        auto marked=[&](int code,const char* fallback){
            const auto* label=scooby::frontend::pad_icon(prefs.game,code);
            return label ? label : fallback;
        };
        if (!slider_row) hint(2,reconnect ? "Reconnect" : "Select",pad ? marked(13,"A") : "Enter",pad ? 36.f : 68.f);
        else hint(2,"Hold",pad ? "D-pad" : "Arrows",80);
        const auto shoulders=std::string(marked(9,"LB"))+" / "+marked(10,"RB");
        hint(3,"Tabs",pad ? shoulders.c_str() : "PgUp / PgDn",pad ? 95.f : 115.f);
        hint(4,in_game ? "Resume" : "Close",pad ? marked(14,"B") : "Esc",pad ? 36.f : 54.f);
    }

    std::string pad_label(int code) const {
        const int button=prefs.game.face_button(code);
        if(auto* name=scooby::frontend::pad_icon(prefs.game,button)) return name;
        return pad_name(button);
    }
    int& binding(int i) { return s.column ? prefs.game.pad[i] : prefs.game.keys[i]; }
    int conflicts(int value) {
        if (!value) return -1;
        int length = s.column ? int(prefs.game.pad.size()) : int(prefs.game.keys.size());
        for (int i=0; i<length; ++i)
            if (i != binding_index() && binding(i)==value) return i;
        return -1;
    }
    void assign(int value) {
        int& current = binding(binding_index());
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
        if (now >= s.deadline || input.keys[27] || pressed(ImGuiKey_Escape) ||
            (s.column && !input.connected)) {
            s.show(Dialog::closed);
            return;
        }
        // Wait for the Enter/A press that opened the prompt to be released.
        // A short B press can itself be assigned, while holding B cancels.
        const int cancel_button = prefs.game.face_button(14);
        const uint32_t b_mask = 1u << (cancel_button-1);
        if (!s.ready) s.ready = neutral;
        else if (input.buttons & b_mask) {
            if (!s.held_b) s.held_b = now;
            if (now - s.held_b >= .65) s.show(Dialog::closed);
        } else if (s.held_b) {
            if (s.column) assign(cancel_button);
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
        text(372,266,19,lilac,format("Binding for {0}",tr(action_names[binding_index()])),480,.5f);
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
        // The modal controls share a centered 744 by 576 layout.
        ox += (width-744)*.5f*scale;
        oy += 72*scale;
        dim(IM_COL32(9,5,20,181));
        Rect box{102,148,540,286};
        fill(box,ink,21);
        ring(box,edge,21);
        if (s.dialog == Dialog::listen) { capture(); return; }
        const bool display = s.dialog == Dialog::display;
        if (back) {
            if (display) action = Action::revert_display;
            s.show(Dialog::closed);
            return;
        }
        const bool reset = s.dialog == Dialog::classic;
        const bool pair = s.dialog == Dialog::leave || reset || display;
        const bool conflict = s.dialog == Dialog::conflict;
        std::string title, body;
        const char* options[4] = {"Change", "Default", "Clear", "Cancel"};
        if (display) {
            title = "Keep this display mode?";
            body = scooby::frontend::size_label(scooby::frontend::dimensions(prefs.display_width,prefs.display_height))
                + "  ·  " + format("Reverting in {0} s", std::to_string(display_seconds));
            options[0] = "Keep";
            options[1] = "Revert";
        } else if (reset) {
            title = "Restore Classic defaults?";
            body = "Turn off all enhancements and return to English.";
            options[0] = "Cancel";
            options[1] = "Restore";
        } else if (pair) {
            title = "Return to the launcher?";
            body = "Any progress since your last in-game save will be lost.";
            options[0] = "Keep playing";
            options[1] = "Return to launcher";
        } else if (conflict) {
            title = "Already in use";
            int other = conflicts(s.candidate);
            if (other < 0) { assign(s.candidate); return; }
            body = format("{0} is assigned to {1}.",
                          tr(s.column ? pad_label(s.candidate) : key_name(s.candidate)),tr(action_names[other]));
            options[0] = "Cancel";
            options[1] = "Swap";
            options[2] = "Use both";
            options[3] = "Replace";
        } else {
            title = tr(s.column ? "Gamepad" : "Keyboard")+"  /  "+tr(action_names[binding_index()]);
            int value = binding(binding_index());
            body = format("Current binding   {0}",tr(s.column ? pad_label(value) : key_name(value)));
        }
        text(372,196,28,paper,title,492,.5f);
        text(372,237,19,lilac,body,492,.5f);
        const int n = pair ? 2 : 4;
        int delta = horizontal + vertical * (pair ? 1 : 2);
        s.choice = (s.choice + n + delta) % n;
        int picked = -1;
        for (int i=0; i<n; ++i) {
            Rect r{126.f+251*(i%2), (pair ? 293.f : 270.f)+58*(i/2), 241,48};
            if (moved && over(r)) s.choice = i;
            bool on = s.choice == i;
            bool warning = (pair && !display && i==1) || (conflict && i==3) || (!pair && !conflict && i==2);
            fill(r,on ? (warning ? peach : lime) : plum);
            center(r,20,on ? ink : warning ? peach : paper,options[i]);
            if (click && over(r)) picked = i;
        }
        text(372,405,17,lilac,"Esc / B   Cancel",430,.5f);
        if (select) picked = s.choice;
        if (picked < 0) return;
        if (display) {
            action = picked == 0 ? Action::keep_display : Action::revert_display;
            s.show(Dialog::closed);
        } else if (reset) {
            if(picked) {
                scooby::frontend::restore_classic(prefs.game);
                action=Action::apply;
            }
            s.show(Dialog::closed);
        } else if (pair) {
            action = picked ? Action::quit : Action::resume;
            s.show(Dialog::closed);
        } else if (conflict) {
            if (!picked) { s.show(Dialog::closed); return; }
            if (picked == 1) binding(conflicts(s.candidate)) = binding(binding_index());
            if (picked == 3) {
                for (int i=conflicts(s.candidate); i>=0; i=conflicts(s.candidate)) binding(i) = 0;
            }
            assign(s.candidate);
        } else if (picked == 0) {
            s.show(Dialog::listen);
            s.deadline = ImGui::GetTime()+12;
        } else if (picked == 1) {
            const Settings defaults;
            assign(s.column ? prefs.game.face_button(defaults.pad[binding_index()]) : defaults.keys[binding_index()]);
        } else if (picked == 2) assign(0);
        else s.show(Dialog::closed);
    }

    Action run(int seconds,bool save_failed) {
        if (scale <= 0) return Action::none;
        display_seconds = seconds;
        if (seconds && s.dialog != Dialog::display) {
            s.show(Dialog::display);
            // Do not confirm with the input that changed the mode.
            first = true;
            click = moved = false;
        } else if (!seconds && s.dialog == Dialog::display) {
            s.show(Dialog::closed);
            first = true;
            click = moved = false;
        }
        if (s.family != prefs.game.profiles.connected) {
            s.family = prefs.game.profiles.connected;
            if (s.column && (s.dialog == Dialog::listen || s.dialog == Dialog::conflict))
                s.show(Dialog::closed);
        }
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
            case 3: enhancements(); break;
            case 4: about(); break;
        }
        footer(save_failed);
        if (modal) dialog();
        return action;
    }
};
} // namespace detail

inline void raw_input(const std::array<bool,256>& keys, uint32_t buttons, bool connected = false) {
    detail::input = {keys,buttons,connected};
}
inline bool capturing() { return detail::selection.dialog != detail::Dialog::closed; }
inline Action draw(scooby::launcher::Preferences& editing, bool first_frame, bool in_game = true,
                   bool opened_by_pad = false, int display_seconds = 0, bool save_failed = false) {
    scooby::ui::set_language(editing.game.language);
    return detail::Panel(editing,first_frame,in_game,opened_by_pad).run(display_seconds,save_failed);
}
} // namespace caper::menu
