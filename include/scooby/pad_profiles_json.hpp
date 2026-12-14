#pragma once
#include "frontend_settings.hpp"
#include <json.hpp>
#include <stdexcept>
#include <string>

namespace scooby::frontend {
inline constexpr std::array<const char*,unsigned(PadFamily::count)> pad_family_keys{
    "shared","xbox","dualshock","dualsense","switch_pro","steam_deck","generic"};

inline nlohmann::json profile_json(const Settings& s) {
    using json=nlohmann::json;
    const auto& bank=s.profiles;
    auto saved=json::object();
    for(unsigned i=0;i<bank.saved.size();++i) {
        if(!bank.saved[i])continue;
        const auto& setup=*bank.saved[i];
        saved[pad_family_keys[i]]={{"pad",setup.pad},{"deadzone",setup.deadzone},
            {"sensitivity",setup.sensitivity},{"rumble",setup.rumble},{"reverse_ab",setup.reverse_ab}};
    }
    return {{"enabled",s.auto_profiles},{"icons",s.pad_icons},{"sensitivity",s.sensitivity},
            {"rumble",s.rumble},{"active",pad_family_keys.at(unsigned(bank.active))},{"saved",saved}};
}

inline void read_profiles(Settings& s,const nlohmann::json& root) {
    if(!root.contains("controller_profiles"))return;
    const auto& data=root.at("controller_profiles");
    s.auto_profiles=data.value("enabled",false);
    s.pad_icons=data.value("icons",false);
    s.sensitivity=data.value("sensitivity",100);
    s.rumble=data.value("rumble",0);
    const auto key=data.value("active",std::string("shared"));
    const auto found=std::find(pad_family_keys.begin(),pad_family_keys.end(),key);
    if(found==pad_family_keys.end())throw std::runtime_error("Unknown controller profile");
    auto& bank=s.profiles;
    bank.active=PadFamily(found-pad_family_keys.begin());
    if(data.contains("saved")) {
        const auto& saved=data.at("saved");
        if(!saved.is_object())throw std::runtime_error("Invalid controller profiles");
        for(unsigned i=0;i<bank.saved.size();++i) {
            const auto* name=pad_family_keys[i];
            if(!saved.contains(name))continue;
            const auto& setup=saved.at(name);
            Settings checked;
            if(setup.at("pad").size()!=checked.pad.size())
                throw std::runtime_error("Controller profile mapping length differs");
            checked.pad=setup.at("pad").get<decltype(checked.pad)>();
            checked.deadzone=setup.at("deadzone").get<int>();
            checked.reverse_ab=setup.at("reverse_ab").get<bool>();
            checked.sensitivity=setup.at("sensitivity").get<int>();
            checked.rumble=setup.at("rumble").get<int>();
            if(!valid(checked) || PadFamily(i)==bank.active)
                throw std::runtime_error("Invalid controller profile");
            bank.saved[i]=PadSetup::capture(checked);
        }
    }
    if(bank.active!=PadFamily::none && !bank.saved[0])
        throw std::runtime_error("Missing shared controller profile");
    select_profile(s,PadFamily::none);
}
} // namespace scooby::frontend
