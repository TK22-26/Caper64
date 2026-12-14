#pragma once
#include <algorithm>
#include <string>
#include <vector>

namespace scooby::frontend {
inline int dimensions(int width,int height) { return (width<<16)|height; }
inline std::string size_label(int size) {
    if(!size) return "Desktop";
    return std::to_string(size>>16)+" × "+std::to_string(size&65535);
}
inline std::vector<int> window_sizes(int width,int height) {
    std::vector<int> choices{dimensions(960,720),dimensions(1280,720),dimensions(1280,800),
        dimensions(1600,900),dimensions(1920,1080),dimensions(2560,1080),dimensions(2560,1440),
        dimensions(3440,1440),dimensions(3840,2160)};
    int current=dimensions(width,height);
    if(std::find(choices.begin(),choices.end(),current)==choices.end()) {
        choices.push_back(current);
        std::sort(choices.begin(),choices.end());
    }
    return choices;
}
inline void add_display_size(std::vector<int>& choices,int width,int height) {
    if(width<640||height<480||width>16384||height>8640) return;
    auto value=dimensions(width,height);
    auto at=std::lower_bound(choices.begin(),choices.end(),value);
    if(at==choices.end() || *at!=value) choices.insert(at,value);
}
} // namespace scooby::frontend
