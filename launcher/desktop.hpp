#pragma once
#include "home.hpp"
#include "enhancements.hpp"
#include "storage_panel.hpp"
#include "glyphs.hpp"
#include <cctype>
#include <utility>

// Share the desktop settings views across both native window backends.
// Input, window lifetimes and persistence stay with their platform hosts.
namespace scooby::launcher::desktop {
inline std::pair<int,int> size(const std::string& page,const fs::path&) {
    if(page=="audio")return {480,280};
    if(page=="language")return {610,192+52*int((installed_languages().size()+1)/2)};
    if(page=="enhancements")return {696,648};
    if(page=="backups")return {594,622};
    if(page=="controllers")return {920,666};
    if(page=="about" || page=="about-licenses")return {720,502};
    if(page=="video")return {720,516};
    if(page=="support")return {560,264};
    if(page=="storage")return {720,370};
    return {720,376};
}

inline std::string icon_button(const std::string& action,const std::string& name,const std::string& icon,bool on=false) {
    return "<button id=\"action-"+action+"\" data-action=\""+action+"\"><img class=\"control-icon\" src=\"art/control-"+icon+(on?"-on.svg":"-off.svg")+"\"/><span>"+escaped(name)+"</span></button>";
}

// Settings serialize the same virtual key numbers on every platform.
using KeyName=std::string(*)(int);
inline constexpr int left_arrow=37,down_arrow=40,space=32;
inline std::string keyboard_label(int key,KeyName key_name) {
    if(key>=left_arrow && key<=down_arrow){static const char* names[]{"Left arrow","Up arrow","Right arrow","Down arrow"};return names[key-left_arrow];}
    if(key==space)return "Space bar";
    if((key>='A' && key<='Z') || (key>='0' && key<='9'))return ui::format("{0} key",std::string(1,char(key)));
    return key_name(key);
}
inline std::string keyboard_glyph(int key,bool on,KeyName key_name) {
    if(!key)return glyph("","",on);
    if(key>=left_arrow && key<=down_arrow)return glyph(std::string("arrow-")+"LURD"[key-left_arrow],"",on);
    return glyph("key",escaped(key==space?"Space":key_name(key)),on);
}

inline std::string video(const Preferences& preferences,const std::vector<int>& resolutions) {
    const auto& s=preferences.game;
    std::string html=R"(<div class="panel"><div class="section-title">DISPLAY <span class="section-hint">Next game launch</span></div>)";
    html+=modes(preferences,resolutions);
    html+=R"(<div class="row toggle-row"><label>Pause when inactive<span class="sub-label">Leave off to use your controller after Alt+Tab.</span></label><button id="action-pause-inactive" class="switch" data-action="pause-inactive"><span/></button></div><p class="panel-note info-note">Choose the aspect ratio in Enhancements.</p></div>)";
    html+=R"(<div class="panel resolution-panel"><div class="section-title">RENDERING</div>)";
    html+=row("Resolution",select("resolution",s.resolution,{{1,"Window"},{0,"1x"},{2,"2x"},{4,"4x"}}));
    html+=R"(<p class="panel-note info-note">Window follows the game window's resolution.</p>)";
    html+=row("Output filtering",select("filtering",s.filtering,{{0,"Smooth pixel scaling"},{1,"Bilinear"},{2,"Nearest"}}))+"</div>";
    return html;
}

inline std::string audio(const frontend::Settings& s) {
    std::string html=R"(<div class="audio-level"><label>Master volume<span id="volume-note" class="sub-label">Music, voices and effects</span></label><span id="volume-value">)"+(s.muted?"Muted":std::to_string(s.volume)+"%")+"</span></div>";
    html+="<div class=\"volume-controls\">"+button("volume-down","-")+"<input id=\"setting-volume\" class=\"volume\" type=\"range\" min=\"0\" max=\"100\" step=\"1\" value=\""+std::to_string(s.volume)+"\" data-setting=\"volume\"/>"+button("volume-up","+")+"</div>";
    html+=R"(<div class="mute-row"><label>Mute<span class="sub-label">Also in the Audio menu · Ctrl+M</span></label><button id="action-mute" class="switch" data-action="mute"><span/></button></div>)";
    return html;
}

inline std::string controllers(const frontend::Settings& s,bool keyboard_tab,bool controller_diagram,
                               int selected_control,const std::string& device_heading,KeyName key_name) {
    std::string html="<div class=\"controller-toolbar\"><div class=\"segments\">"+icon_button("controls-controller","Controller","controller",!keyboard_tab)+icon_button("controls-keyboard","Keyboard","keyboard",keyboard_tab)+"</div><div class=\"device-info\">"+device_heading+"<p id=\"controller-status\" class=\"small muted\"></p></div><span id=\"device-pill\" class=\"device-pill\"><span class=\"status-dot\"/><span id=\"device-state\"/></span></div>";
    html+="<div class=\"controller-content\"><div class=\"controller-hint\"><span>"+std::string(controller_diagram && !keyboard_tab?"Pick an N64 control or click a part of the controller, then Rebind.":"Click a binding, let go of everything, then press the new input. Esc cancels.")+"</span>";
    if(!keyboard_tab)html+="<div class=\"segments\">"+button("controls-list","List")+button("controls-diagram","Controller view")+"</div>";
    html+="</div>";
    const auto binding=[&](unsigned i){
        const bool fixed=!keyboard_tab && i>=14;
        const bool diagram=controller_diagram && !keyboard_tab;
        const bool selected=diagram && int(i)==selected_control;
        const int code=keyboard_tab?s.keys[i]:fixed?23:s.pad[i];
        const int label_code=s.face_button(code);
        constexpr const char* stick[]={"Left stick up","Left stick down","Left stick left","Left stick right"};
        const auto name=keyboard_tab?keyboard_label(code,key_name):fixed?std::string(stick[i-14]):pad_name(s,label_code);
        const auto icon=keyboard_tab?keyboard_glyph(code,selected,key_name):pad_glyph(s,label_code,i,selected,diagram?22:24);
        std::string duplicate;
        if(code && !fixed)for(unsigned j=0;j<(keyboard_tab?18u:14u);++j)if(j!=i && (keyboard_tab?s.keys[j]:s.pad[j])==code){duplicate=ui::format("Also {0}",ui::tr(frontend::action_names[j]));break;}
        std::string label=frontend::action_names[i];if(i>=10){label=label.substr(label.find(' ')+1);label[0]=char(std::toupper(label[0]));}
        const auto action=(diagram?"select-pad-":keyboard_tab?"key-":"pad-")+std::to_string(i);
        if(diagram)return "<button id=\"action-"+action+"\" data-action=\""+action+"\" class=\"diagram-row"+std::string(selected?" binding-selected":"")+"\"><span class=\"diagram-label\">"+escaped(label)+"</span>"+icon+"<span class=\"binding-name\">"+escaped(name)+"</span></button>";
        std::string result="<div class=\"binding-row"+std::string(selected?" binding-selected":"")+"\"><label>"+escaped(label)+"</label>";
        result+="<button id=\"action-"+action+"\" data-action=\""+action+"\""+(fixed?" disabled=\"disabled\" title=\""+escaped(ui::tr("Left stick"))+"\"":"")+">"+icon+"<span class=\"binding-name\">"+escaped(name)+"</span><span class=\"duplicate\">"+escaped(duplicate)+"</span></button>";
        result+="<button id=\"action-clear-"+std::to_string(i)+"\" class=\"clear-binding"+std::string(fixed || !code?" disabled":"")+"\" title=\""+escaped(ui::tr("Clear")+" "+ui::tr(label))+"\" data-action=\"clear-"+std::to_string(i)+"\""+(fixed || !code?" disabled=\"disabled\"":"")+"><img class=\"clear-rest\" src=\"art/control-clear-off.svg\"/><img class=\"clear-hover\" src=\"art/control-clear-hover.svg\"/><img class=\"clear-active\" src=\"art/control-clear-active.svg\"/></button></div>";
        return result;
    };
    const auto group=[&](const char* title,unsigned first,unsigned last,bool wide){
        std::string result="<div class=\"binding-group"+std::string(wide?" wide":"")+"\"><div class=\"section-title\">"+title+"</div><div class=\"bindings\">";
        for(unsigned i=first;i<last;++i)result+=binding(i);
        return result+"</div></div>";
    };
    if(controller_diagram && !keyboard_tab)html+="<div class=\"diagram-view\"><div class=\"diagram-bindings\">";
    html+=group("BUTTONS",0,6,true)+"<div class=\"binding-columns\">"+group("C BUTTONS",6,10,false)+group("D-PAD",10,14,false)+group("ANALOG STICK",14,18,false)+"</div>";
    if(controller_diagram && !keyboard_tab){
        const int code=selected_control>=14?23:s.pad.at(selected_control);
        const int position=diagram_button(s,code);
        const auto art=position && position!=11 && position!=12?"art/controller-highlight-"+std::to_string(position)+".svg":"art/controller-xbox.svg";
        html+="</div><div class=\"diagram-art\"><div class=\"controller-picture\"><img src=\""+art+"\"/>";
        struct Hit{int code;float x,y,w,h;};
        for(const auto hit:{Hit{17,220,165,130,40},Hit{18,632,165,130,40},Hit{9,190,206,190,55},Hit{10,601,206,190,55},Hit{23,218,299,104,104},Hit{19,553,427,104,104},Hit{5,531,324,46,46},Hit{6,406,324,46,46},Hit{1,353,414,50,46},Hit{2,353,498,50,46},Hit{3,313,454,46,50},Hit{4,397,454,46,50},Hit{13,682,377,62,62},Hit{14,740,320,62,62},Hit{15,625,320,62,62},Hit{16,682,262,62,62}}) {
            const int raw=diagram_button(s,hit.code);
            std::string mark,style;
            if(s.pad_icons && hit.code>=13 && hit.code<=16) {
                const int label=s.face_button(raw);
                const auto* icon=frontend::pad_icon(s,label);
                mark=icon?icon:pad_glyph_key(label,0);
                style=std::string("text-align:center;font-size:14dp;color:")+(code==raw?"#10170a;":"#eee9f7;");
            }
            html+="<button id=\"diagram-input-"+std::to_string(raw)+"\" data-action=\"diagram-input-"+std::to_string(raw)+"\" class=\"diagram-hit\" style=\""+style+"left:"+std::to_string((hit.x-40)/904*100)+"%;top:"+std::to_string((hit.y-140)/680*100)+"%;width:"+std::to_string(hit.w/904*100)+"%;height:"+std::to_string(hit.h/680*100)+"%;\">"+mark+"</button>";
        }
        const int label_code=s.face_button(code);
        html+="</div><div class=\"diagram-selection\">"+pad_glyph(s,label_code,selected_control,true,36)+"<div><strong>N64 "+escaped(ui::tr(frontend::action_names.at(selected_control)))+"</strong><span class=\"sub-label\">"+(selected_control>=14?"Left stick":pad_name(s,label_code))+"</span></div>"+button("clear-"+std::to_string(selected_control),"Clear",selected_control>=14)+button("pad-"+std::to_string(selected_control),"Rebind",selected_control>=14)+"</div></div></div>";
    }
    html+="<div id=\"controller-tuning\" class=\"controller-tuning\""+std::string(controller_diagram && !keyboard_tab?" style=\"display:none\"":"")+"><div class=\"section-title\">"+std::string(keyboard_tab?"KEYBOARD STICK":"ANALOG STICK")+"</div>";
    if(keyboard_tab)html+="<p class=\"panel-note\">Keys push the N64 stick all the way in one direction. There is no half-tilt on a keyboard, so walking slowly needs a controller.</p>";
    else html+="<div class=\"tuning-columns\"><div>Dead zone<span id=\"deadzone-value\" class=\"tuning-value\">"+std::to_string(s.deadzone)+"%</span><input id=\"setting-deadzone\" data-setting=\"deadzone\" class=\"resolution\" type=\"range\" min=\"5\" max=\"40\" step=\"1\" value=\""+std::to_string(s.deadzone)+"\"/></div><div>Stick sensitivity<span id=\"sensitivity-value\" class=\"tuning-value\">"+std::to_string(s.sensitivity)+"%</span><input id=\"setting-sensitivity\" data-setting=\"sensitivity\" class=\"resolution\" type=\"range\" min=\"50\" max=\"150\" step=\"1\" value=\""+std::to_string(s.sensitivity)+"\"/></div></div>";
    html+="</div></div>";
    return html;
}

inline std::string controller_footer(bool keyboard_tab,const frontend::Settings& s) {
    auto html=icon_button("reset-controls",keyboard_tab?"Restore keyboard defaults":"Restore controller defaults","reset");
    if(!keyboard_tab)html+=button("reverse-ab",s.reverse_ab?"A/B labels · Reversed":"A/B labels · Standard");
    return html+button("close","Done");
}

inline std::string support(bool busy) {
    std::string html=R"(<div class="panel"><div class="section-title">SUPPORT REPORT</div>)";
    html+="<p>Save a troubleshooting report on this computer.</p>";
    html+="<p class=\"panel-note\">Review the report before choosing whether to share it.</p>";
    html+="<div class=\"case-links\">"+button("export","Create report",busy)+button("exports","Open report folder");
    return html+"</div></div>";
}

struct LicenseEntry { const char *name, *license, *file; };
inline constexpr LicenseEntry notices[]{
    {"Original project code","MIT","ui/Caper64-LICENSE.txt"},
    {"RmlUi","MIT","ui/RmlUi-LICENSE.txt"},
    {"FreeType","FreeType License","ui/FreeType-LICENSE.txt"},
    {"nlohmann JSON","MIT","ui/nlohmann-json-LICENSE.txt"},
    {"JFG adaptations","MIT","ui/JFG-LICENSE.txt"},
    {"Creepster","OFL 1.1","ui/fonts/creepster-OFL.txt"},
    {"Fredoka","OFL 1.1","ui/fonts/fredoka-OFL.txt"},
    {"JetBrains Mono","OFL 1.1","ui/fonts/jetbrainsmono-OFL.txt"},
    {"Caper UI · Noto Sans","OFL 1.1","licenses/launcher-fonts/Noto-Sans-LICENSE"},
    {"Caper UI · Noto CJK","OFL 1.1","licenses/launcher-fonts/Noto-CJK-LICENSE"},
    {"FidelityFX FSR 1","MIT","licenses/fsr1/LICENSE"}
};
inline constexpr int last_notice=int(std::size(notices))-1;

inline std::string about(bool show_licenses,int selected_license,const fs::path& root,const std::string& revision) {
    std::string html="<div class=\"about-tabs\">"+button("about","About")+button("about-licenses","Licenses and notices")+"</div><div class=\"case-paper\">";
    if(show_licenses) {
        html+="<div class=\"license-layout\"><div class=\"license-list\"><p>Third-party software in this build</p>";
        for(int i=0;i<=last_notice;++i)html+=button("license-"+std::to_string(i),notices[i].name);
        const auto& notice=notices[std::clamp(selected_license,0,last_notice)];
        std::ifstream stream(root/notice.file);
        std::string text((std::istreambuf_iterator<char>(stream)),{});
        html+="</div><div class=\"license-detail\"><h3>"+std::string(notice.name)+"</h3><span class=\"small muted\">"+notice.license+"</span><div class=\"license-text\">"+escaped(text)+"</div>"+button("notices","Complete game/runtime notices")+"</div></div>";
    }else {
        html+=R"(<div class="case-file"><div class="case-copy"><div class="case-eyebrow">CASE FILE · NATIVE PC PORT</div><div class="case-title">Caper64</div><div class="case-subtitle">Scooby-Doo! Classic Creep Capers</div><p>Play the Nintendo 64 game on PC with your own ROM, using a controller or keyboard.</p><p class="case-notice">Scooby-Doo and all related characters and elements are trademarks of their respective owners. This is an unofficial fan project, not affiliated with or endorsed by them. No game data is included.</p><div class="case-links">)"+button("guide","Project guide")+button("support","Support report")+R"(</div></div><div class="case-tag"><div class="stamp">CASE OPEN</div><div class="evidence-tag"><img class="tag-shape" src="art/evidence-tag.svg"/><div class="section-title">EVIDENCE · BUILD</div><label>Version</label><span>v)" CAPER_VERSION R"(</span><label>Built</label><span>)"+std::string(__DATE__)+R"(</span><label>Game ROM version</label><span>)"+(revision.empty()?"No ROM selected":"USA "+escaped(revision))+"</span>"+button("copy-build","Copy build info")+R"(</div><div class="stamp confidential">CONFIDENTIAL</div></div></div>)";
    }
    html+="</div>";
    return html;
}
} // namespace scooby::launcher::desktop
