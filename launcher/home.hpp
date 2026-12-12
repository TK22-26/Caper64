#pragma once
#include "settings.hpp"
#include <RmlUi/Core.h>
#include <algorithm>
#include <string>
#include <vector>

namespace scooby::launcher {
inline std::string escaped(const std::string& s) {
    std::string out;for(char c:s) {if(c=='&')out+="&amp;";else if(c=='<')out+="&lt;";else if(c=='>')out+="&gt;";
        else if(c=='\"')out+="&quot;";else out+=c;}return out;
}

inline std::string button(const std::string& action,const std::string& label,bool disabled=false) {
    return "<button id=\"action-"+escaped(action)+"\" data-action=\""+escaped(action)+"\""+(disabled?" class=\"disabled\" disabled=\"disabled\"":"")+"><span>"+escaped(label)+"</span></button>";
}
inline std::string row(const std::string& label,const std::string& controls) {return "<div class=\"row\"><label>"+escaped(label)+"</label>"+controls+"</div>";}
inline std::string menu_shortcut(const std::string& action,const std::string& label,const std::string& shortcut) {
    return "<button id=\"action-"+action+"\" data-action=\""+action+"\"><span>"+escaped(label)+"</span><span class=\"menu-shortcut\">"+escaped(shortcut)+"</span></button>";
}

struct TextLanguage {
    const char* code;
    const char* name;
};

inline std::vector<TextLanguage> installed_languages(const fs::path& root) {
    constexpr TextLanguage packs[]{
        {"pt-BR","Brazilian Portuguese"}, {"zh-Hans","Chinese (Simplified)"},
        {"fr","French"}, {"de","German"}, {"ja","Japanese"}, {"ko","Korean"},
        {"pl","Polish"}, {"ru","Russian"}, {"es","Spanish"}
    };
    std::vector<TextLanguage> available{{"en","English"}};
    for(auto language:packs) {
        std::error_code ec;
        if(fs::is_regular_file(root/"languages"/(std::string(language.code)+".c64lang"),ec))
            available.push_back(language);
    }
    return available;
}

inline std::string language_menu(const fs::path& root) {
    return installed_languages(root).size()>1 ? button("language","Text language") : "";
}

inline std::string language_panel(const fs::path& root,const fs::path& profile) {
    const auto available=installed_languages(root);
    std::ifstream input(profile/"language.txt");
    std::string selected;
    input.width(16);
    input>>selected;
    if(std::none_of(available.begin(),available.end(),[&](auto language){return selected==language.code;}))
        selected="en";
    std::string html=R"(<p class="language-help">Only in-game messages change. Voices stay in English.</p><div class="language-options">)";
    for(auto language:available) {
        html+="<button data-action=\"language-"+std::string(language.code)+"\"";
        if(selected==language.code)html+=" class=\"selected\"";
        html+="><span class=\"language-dot\"/><span>"+std::string(language.name)+"</span></button>";
    }
    return html+"</div>";
}

inline void save_language(const fs::path& root,const fs::path& profile,const std::string& code) {
    for(auto language:installed_languages(root)) {
        if(code!=language.code)continue;
        atomic_text(profile/"language.txt",code);
        return;
    }
    throw std::runtime_error("This text language is no longer installed.");
}

inline std::string select(const std::string& id,int value,const std::vector<std::pair<int,std::string>>& choices) {
    std::string out="<select id=\"setting-"+id+"\" data-setting=\""+id+"\">";
    for(const auto& [v,name]:choices)out+="<option value=\""+std::to_string(v)+"\""+(v==value?" selected=\"selected\"":"")+">"+escaped(name)+"</option>";
    return out+"</select>";
}

inline std::string pad_name(int code) {
    static const char* names[]{"Unbound","D-pad up","D-pad down","D-pad left","D-pad right","Menu button","View button","Left stick click","Right stick click",
        "Left bumper","Right bumper","Button 11","Button 12","A button","B button","X button","Y button","Left trigger","Right trigger","Right stick up","Right stick down","Right stick left","Right stick right"};
    return names[std::clamp(code,0,22)];
}

inline bool ready_to_play(const json& catalog,const std::string& revision) {
    if(!catalog.contains("roms")) return false;
    for(const auto& item : catalog["roms"])
        if(item.value("revision","")==revision) return item.value("ready",false);
    return false;
}

inline void update_home(Rml::ElementDocument& doc,const json& catalog,const std::string& revision,bool busy) {
    const bool ready=ready_to_play(catalog,revision);
    doc.SetClass("rom-ready",ready);
    doc.GetElementById("version")->SetInnerRML("Unofficial fan project · v" CAPER_VERSION);
    doc.GetElementById("revision")->SetInnerRML("USA " + escaped(revision) + "  ·  ROM verified");
    doc.GetElementById("rom-status")->SetInnerRML(busy ? "Checking game files..." :
        "Choose your USA 1.0 or 1.1 cartridge dump.<br/>.z64, .n64 and .v64 files are supported.");
    for(const auto* id : {"play","footer-play","import","swap-rom"}) {
        auto* control=doc.GetElementById(id);
        const bool disabled=busy || (control->GetAttribute<Rml::String>("data-action","")=="play" && !ready);
        control->SetClass("disabled",disabled);
        if(disabled) control->SetAttribute("disabled","");
        else control->RemoveAttribute("disabled");
    }
}
}
