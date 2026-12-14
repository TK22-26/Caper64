#pragma once
#include "scooby/frontend_settings.hpp"
// Controller glyphs and keyboard labels.
// Text stays in RmlUi so keyboard labels use the bundled font at display DPI.
#include <string>
#include <cmath>
#include <algorithm>

namespace scooby::launcher {
inline std::string glyph(const std::string& key, const std::string& text, bool on=false, int size=24) {
    const bool keyboard=key=="key";
    const bool shoulder=key=="LT" || key=="RT" || key=="LB" || key=="RB";
    const bool empty=key.empty();
    const bool stick=key.rfind("LS",0)==0 || key.rfind("RS",0)==0;
    const bool direction=stick && key.size()==4;
    const bool arrow=key.rfind("arrow-",0)==0;
    const bool image=shoulder || key=="DU" || key=="DD" || key=="DL" || key=="DR" || key=="MENU" || key=="VIEW" || arrow;
    const int width=shoulder?int(std::round(size*1.28)):keyboard?std::max(size,int(std::round(text.size()*size*.26+size*.62))):size;
    const bool symbol=!keyboard && !text.empty() && static_cast<unsigned char>(text.front())>=0x80;
    const int font=int(std::round(size*(symbol?.60:keyboard && text.size()>1?.34:text.size()<=1?.44:text.size()==2?.36:.29)));
    const auto px=[](int n){return std::to_string(n)+"dp";};
    std::string cls="glyph";
    if(on)cls+=" glyph-on";
    if(keyboard || arrow)cls+=" glyph-key";
    if(shoulder)cls+=" glyph-shoulder";
    if(empty)cls+=" glyph-empty";
    std::string out="<span class=\""+cls+"\" style=\"width:"+px(width)+";height:"+px(size)+";font-size:"+px(font)+";border-radius:"+px(keyboard || arrow?int(std::round(size*.2)):size/2)+";\">";
    const auto suffix=on?"-on.svg":"-off.svg";
    if(image) {
        const int icon=shoulder?width:int(std::round(size*.56));
        const int height=shoulder?int(std::round(width*34./46)):key=="MENU" || key=="VIEW"?int(std::round(size*.44)):icon;
        out+="<img class=\"glyph-art\" src=\"art/glyph-"+key+suffix+"\" style=\"width:"+px(icon)+";height:"+px(height)+";\"/>";
    }
    if(shoulder) {
        const auto x=key=="LT"?"66%":key=="RT"?"34%":"50%";
        const auto y=key=="LT" || key=="RT"?"66%":"50%";
        out+="<span class=\"glyph-shoulder-label\" style=\"left:"+std::string(x)+";top:"+y+";font-size:"+px(int(std::round(size*.3)))+";\">"+text+"</span>";
    } else if(direction) {
        out+="<span class=\"glyph-stick-label\">"+key.substr(0,2)+"</span><img class=\"glyph-direction\" src=\"art/glyph-arrow-"+key.substr(3)+suffix+"\"/>";
    } else if(!image)out+="<span>"+(empty?"&#8212;":text)+"</span>";
    return out+"</span>";
}
inline std::string pad_glyph_key(int code, unsigned action) {
    static const char* keys[]{"","DU","DD","DL","DR","MENU","VIEW","LSB","RSB","LB","RB","11","12","A","B","X","Y","LT","RT","RS_U","RS_D","RS_L","RS_R"};
    if(action>=14)return std::string("LS_")+"UDLR"[action-14];
    return keys[std::clamp(code,0,22)];
}
inline std::string pad_glyph(const frontend::Settings& s,int label,unsigned action,bool selected,int size) {
    const auto key=pad_glyph_key(label,action);
    if(const auto* icon=frontend::pad_icon(s,label)) {
        // Replace the Xbox Menu/View artwork as well as its caption.
        if(label==5 || label==6)
            return glyph(s.profiles.connected==frontend::PadFamily::switch_pro ? icon : "key",icon,selected,size);
        return glyph(key,icon,selected,size);
    }
    return glyph(key,key,selected,size);
}

// The diagram names buttons by position. SDL can report Nintendo's face
// buttons by their printed labels. Both the diagram highlight and its click
// target must use the same conversion between bindings and positions.
inline int diagram_button(const frontend::Settings& s,int code) {
    if(!s.pad_icons || code<13 || code>16)return code;
    code=s.face_button(code);
    if(s.profiles.connected==frontend::PadFamily::switch_pro)
        return code<=14 ? 27-code : 31-code;
    return code;
}
}
