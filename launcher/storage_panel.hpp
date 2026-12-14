#pragma once
#include "home.hpp"
#include "storage.hpp"

namespace scooby::launcher::desktop {

// The selected location belongs to the installation, not the profile being
// copied. A shortcut or an external launcher can pin one profile for a run.
struct DataFolder {
    fs::path install, fallback, current;
    bool pinned=false;

    void start(const fs::path& location,const fs::path& standard,
               const fs::path& override_path,bool portable) {
        install=location;
        fallback=standard;
        pinned=portable || !override_path.empty();
        current=fs::absolute(override_path.empty() ?
            storage::resolve(install,fallback,portable) : override_path).lexically_normal();
    }
};

struct FolderPanel {
    DataFolder paths;
    fs::path destination;
    std::string message;
    static constexpr auto failure="Could not change the data folder. Check that it is writable and no other copy is running.";

    static std::string path_text(const fs::path& path) {
        const auto text=path.u8string();
        return escaped(std::string(text.begin(),text.end()));
    }
    void select(const fs::path& target) {
        if(paths.pinned || target.empty())return;
        message.clear();
        std::error_code error;
        if(fs::equivalent(target,paths.current,error)) {
            destination.clear();
            message="This is already your data folder.";
        } else destination=target;
    }
    // Return true only after the copy and location record both succeeded.
    bool act(const std::string& action) {
        if(paths.pinned)return false;
        if(action=="folder-portable")select(paths.install/"userdata");
        else if(action=="folder-default")select(paths.fallback);
        else if(action=="folder-cancel") {
            destination.clear();
            message.clear();
        } else if(action=="folder-apply" && !destination.empty()) {
            try {
                if(storage::change(paths.install,paths.current,destination))return true;
                message="This is already your data folder.";
            } catch(const std::exception&) {
                message=failure;
            }
            destination.clear();
        }
        return false;
    }
    std::string render() const {
        const bool confirm=!destination.empty();
        std::string html=R"(<div class="panel"><div class="section-title">)";
        html+=confirm?"Use this folder?":"Data folder";
        html+=R"(</div><p class="folder-path">)"+path_text(confirm?destination:paths.current)+"</p>";
        if(confirm) {
            html+=R"(<p class="panel-note">Caper64 will copy missing files and restart. Originals and existing files in this folder will stay untouched.</p></div>)";
            return html+"<div class=\"upgrade-actions\">"+button("folder-cancel","Cancel")+
                button("folder-apply","Copy and restart")+"</div>";
        }
        html+=R"(<p class="panel-note">Keep your imported ROMs, saves, backups and settings together.</p></div>)";
        if(paths.pinned)
            return html+"<p>A launch option controls this folder. Open Caper64 normally to change it.</p>";
        html+=R"(<p class="panel-note">Choose Portable folder to keep your data beside Caper64.</p>)";
        return html+"<div class=\"folder-actions\">"+button("folder-choose","Change directory...")+
            button("folder-portable","Portable folder")+button("folder-default","Default folder")+"</div>";
    }
};
} // namespace scooby::launcher::desktop
