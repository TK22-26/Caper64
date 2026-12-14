#pragma once
#include "settings.hpp"
#include "localize.hpp"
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

inline uint32_t available_language_mask=1;

// The game owns the file while it runs. Mirror only its language and leave
// pending drafts, input profiles and unsaved bindings alone.
enum class LanguageUpdate { retry, unchanged, changed };
inline LanguageUpdate mirror_language(Preferences& prefs,const fs::path& profile) {
    try {
        const auto update=deserialize(read_json(profile/"settings.json"));
        int language=frontend::installed_language(update.game.language,available_language_mask);
        if(language==prefs.game.language)return LanguageUpdate::unchanged;
        prefs.game.language=language;
        return LanguageUpdate::changed;
    } catch(const std::exception&) {
        // Never consume a notification until the new file can be read.
        return LanguageUpdate::retry;
    }
}
inline std::vector<TextLanguage> installed_languages() {
    std::vector<TextLanguage> available;
    for(unsigned i=0;i<frontend::language_codes.size();++i)
        if(available_language_mask&(1u<<i))
            available.push_back({frontend::language_codes[i],frontend::language_names[i]});
    return available;
}

inline std::string language_menu() {
    return installed_languages().size()>1 ? button("language","Language") : "";
}

inline std::string language_panel(int selected) {
    std::string html=R"(<p class="language-help">Change the launcher, menus and game text together. Voices stay in English.</p><div class="language-options">)";
    for(auto language:installed_languages()) {
        html+="<button data-action=\"language-"+std::string(language.code)+"\"";
        if(selected==frontend::language_index(language.code))html+=" class=\"selected\"";
        html+="><span class=\"language-dot\"/><span>"+std::string(language.name)+"</span></button>";
    }
    return html+"</div>";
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

inline std::string pad_name(const frontend::Settings& s,int display_code) {
    if(const auto* icon=frontend::pad_icon(s,display_code))return icon;
    return pad_name(display_code);
}

inline bool ready_to_play(const json& catalog,const std::string& revision) {
    if(!catalog.contains("roms")) return false;
    for(const auto& item : catalog["roms"])
        if(item.value("revision","")==revision) return item.value("ready",false);
    return false;
}

inline void update_confirm_button(Rml::ElementDocument& doc,const frontend::Settings& game) {
    auto symbol=frontend::pad_icon(game,13);
    doc.GetElementById("footer-confirm")->SetInnerRML(symbol ? escaped(symbol) : "A");
}

inline void update_home(Rml::ElementDocument& doc,const json& catalog,const std::string& revision,bool busy) {
    refresh_labels(doc);
    const bool ready=ready_to_play(catalog,revision);
    doc.SetClass("rom-ready",ready);
    doc.GetElementById("revision")->SetInnerRML(escaped(ui::format("USA {0}  ·  ROM verified",revision)));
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
