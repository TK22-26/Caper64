#pragma once
#include "home.hpp"
#include "scooby/display_modes.hpp"
#include "scooby/enhancements.hpp"
#include "scooby/pak_image.hpp"

#include <ctime>
#include <optional>

namespace scooby::launcher::desktop {
inline std::string modes(const Preferences& p,const std::vector<int>& resolutions) {
    std::string out=row("Window mode",select("mode",p.window_mode(),{{0,"Windowed"},{1,"Borderless"},{2,"Fullscreen"}}));
    if(p.window_mode()==1)
        return out+R"(<p class="panel-note">Borderless uses your desktop resolution.</p>)";
    const bool display=p.window_mode()==2;
    const auto sizes=display?resolutions:frontend::window_sizes(p.width,p.height);
    std::vector<std::pair<int,std::string>> options;
    for(int n:sizes)options.emplace_back(n,frontend::size_label(n));
    int selected=display?frontend::dimensions(p.display_width,p.display_height):frontend::dimensions(p.width,p.height);
    if(std::find(sizes.begin(),sizes.end(),selected)==sizes.end())selected=0;
    return out+row(display?"Display resolution":"Window size",
                   select(display?"display-size":"window-size",selected,options));
}
inline bool set_mode(Preferences& p,const std::string& key,int value) {
    if(key=="mode" && value>=0 && value<=2) p.window_mode(value);
    else if(key=="window-size" && value>0){p.width=value>>16;p.height=value&65535;}
    else if(key=="display-size" && value>=0){p.display_width=value>>16;p.display_height=value&65535;}
    else return false;
    return true;
}
inline const char* enhancement_note(const frontend::Settings& game) {
    // Profiles can move between Windows and Linux or to an unsupported GPU.
    // Explain why a saved selection is still visible but currently inactive.
    if (game.refresh==frontend::dlss_frame_generation &&
        frontend::frame_generation.load()!=frontend::FrameGeneration::available)
        return frontend::frame_generation_hint();
    return "Preferences are saved automatically.";
}

inline std::string enhancements(const frontend::Settings& s,bool confirm_reset) {
    if(confirm_reset) {
        std::string html=R"(<div class="panel"><div class="section-title">Restore Classic defaults?</div>)"
            R"(<p>Turn off all enhancements and return to English.</p>)"
            R"(<p class="panel-note">Your saves, backups and custom bindings are kept.</p></div>)";
        return html+"<div class=\"upgrade-actions\">"+button("classic-cancel","Cancel")+
            button("classic-confirm","Restore")+"</div>";
    }
    using namespace frontend;
    const auto& names=enhancement_labels;
    auto choices=[](const auto& labels) {
        std::vector<std::pair<int,std::string>> v;
        for(int i=0;i<int(labels.size());++i)v.emplace_back(i,labels[i]);
        return v;
    };
    auto languages=installed_languages();
    std::vector<std::pair<int,std::string>> lang,rates;
    for(auto l:languages)lang.emplace_back(language_index(l.code),l.name);
    for(int i=0;i<refresh_choice_count(s);++i)rates.emplace_back(refresh_rates[i],frontend::refresh_labels[i]);
    auto toggle=[&](int index,std::string key,bool value) {
        return "<div class=\"row toggle-row\"><label>"+std::string(names[index])+"</label><button class=\"switch"+
            (value?" selected":"")+"\" data-action=\""+key+"\"><span/></button></div>";
    };
    std::string html=R"(<div class="panel"><div class="section-title">Picture and language</div>)";
    html+=row(names[0],select("language",s.language,lang));
    html+=row(names[1],select("aspect",s.aspect,choices(aspect_labels)));
    html+="<p class=\"panel-note aspect-warning\">"+escaped(aspect_warning)+"</p>";
    html+=row(names[2],select("refresh",s.refresh,rates));
    html+=row(names[3],select("upscaler",s.upscaler,choices(upscaler_labels)));
    html+=R"(</div><div class="panel"><div class="section-title"><span>Controller and saves</span>)";
    if(s.profiles.connected!=PadFamily::none)
        html+=R"(<span class="section-hint">)"+escaped(family_name(s))+"</span>";
    html+="</div>";
    html+=toggle(4,"save-backups",s.backups)+toggle(5,"auto-profiles",s.auto_profiles)+toggle(6,"pad-icons",s.pad_icons);
    html+="<div class=\"row rumble\"><label>Vibration</label><input class=\"volume\" type=\"range\" min=\"0\" max=\"100\" step=\"1\" value=\""+
        std::to_string(s.rumble)+"\" data-setting=\"rumble\"/><span id=\"rumble-value\">"+std::to_string(s.rumble)+"%</span></div>";
    html+="</div><div class=\"upgrade-actions\">"+button("backups","Restore a save backup")+
        button("classic-prompt","Restore Classic defaults")+"</div>";
    return html;
}
inline bool edit_enhancement(frontend::Settings& s,const std::string& key,int value=0) {
    if(key=="language")s.language=frontend::installed_language(value,available_language_mask);
    else if(key=="aspect")s.aspect=value;
    else if(key=="refresh")s.refresh=value;
    else if(key=="upscaler")s.upscaler=value;
    else if(key=="rumble")s.rumble=value;
    else if(key=="save-backups")s.backups=!s.backups;
    else if(key=="auto-profiles")s.auto_profiles=!s.auto_profiles;
    else if(key=="pad-icons")s.pad_icons=!s.pad_icons;
    else return false;
    if(!frontend::valid(s))throw std::runtime_error("Invalid game settings");
    return true;
}
inline void merge_enhancements(frontend::Settings& dst,const frontend::Settings& src) {
    dst.language=src.language;
    dst.aspect=src.aspect;
    dst.refresh=src.refresh;
    dst.upscaler=src.upscaler;
    dst.backups=src.backups;
    dst.auto_profiles=src.auto_profiles;
    dst.pad_icons=src.pad_icons;
    if(dst.profiles.active==src.profiles.active)dst.rumble=src.rumble;
}

// Keep the exact revision and identity of the selected copy between clicks.
// Never restore by index into a newly refreshed list.
struct BackupPanel {
    std::vector<PakImage::Backup> entries;
    std::optional<PakImage::Backup> pending;
    std::string message,revision;
    fs::path file;

    void open(const fs::path& profile,const std::string& rev) {
        revision=rev;
        file=profile/"saves"/("scooby-usa-"+rev)/"controller-1.mpk";
        pending.reset();
        message.clear();
        refresh();
    }
    void refresh() {
        entries.clear();
        try {entries=PakImage::history(file);}
        catch(const std::exception&){message="Cannot read the backups folder.";}
    }
    void handle(const std::string& action) {
        message.clear();
        if(action=="backup-cancel")pending.reset();
        else if(action.starts_with("backup-pick-")) {
            auto i=std::stoul(action.substr(12));
            if(i<entries.size()) pending=entries[i];
        } else if(action=="backup-restore" && pending) {
            const auto selected=*pending;
            pending.reset();
            try {
                PakImage::restore(file,selected);
                message="Backup restored.";
            } catch(const std::exception&) {
                message="Restore failed. Close the game and check the backup file.";
            }
            refresh();
        }
    }
    static std::string date(PakImage::Backup item) {
        std::time_t value=std::time_t(item.milliseconds/1000);
        std::tm parts{};
#ifdef _WIN32
        if(localtime_s(&parts,&value)) return "—";
#else
        if(!localtime_r(&value,&parts)) return "—";
#endif
        char label[32]{};
        std::strftime(label,sizeof(label),"%Y-%m-%d   %H:%M:%S",&parts);
        return label;
    }
    std::string render() const {
        std::string out=R"(<div class="panel"><div class="section-title">Controller Pak <span class="section-hint">USA )"+revision+"</span></div>";
        if(pending) {
            out+="<p class=\"restore-date\">"+date(*pending)+"</p><p>Replace all three save files?</p>"
                 "<p class=\"panel-note\">A copy of the current Pak will be kept so you can undo the restore.</p></div>";
            return out+"<div class=\"upgrade-actions\">"+button("backup-cancel","Cancel")+button("backup-restore","Restore")+"</div>";
        }
        out+="<p class=\"panel-note\">Each backup contains all three save files. Times are local.</p></div>";
        if(entries.empty())out+="<p>Enable save backups in Enhancements, then save in the game.</p>";
        for(size_t i=0;i<entries.size();++i) {
            out+="<div class=\"backup-row\"><span class=\"muted\">"+std::to_string(i+1)+"</span><span class=\"backup-time\">"+
                date(entries[i])+"</span>"+button("backup-pick-"+std::to_string(i),"Choose")+"</div>";
        }
        return out;
    }
};
} // namespace scooby::launcher::desktop
