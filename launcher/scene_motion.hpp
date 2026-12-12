#pragma once
// SVG textures contain static geometry.
// The native scene owns time, transforms and opacity, including reduced motion.
#include <RmlUi/Core.h>
#include <algorithm>
#include <cmath>
#include <string>

namespace scene_motion {
inline double phase(double time,double duration){return time/duration-std::floor(time/duration);}
inline double ease(double x){
    // CSS ease-in-out: cubic-bezier(.42, 0, .58, 1).
    double lo=0,hi=1,t=.5;
    for(int i=0;i<18;++i){t=(lo+hi)/2;const double u=1-t;const double v=3*u*u*t*.42+3*u*t*t*.58+t*t*t;if(v<x)lo=t;else hi=t;}
    return 3*(1-t)*t*t+t*t*t;
}
inline double alternate(double time,double duration){const double p=phase(time,duration*2)*2;return ease(p<=1?p:2-p);}
inline void update(Rml::ElementDocument* doc,double time){
    auto* home=doc->GetElementById("home");if(!home || !home->IsVisible(true))return;
    const bool reduced=doc->IsClassSet("reduced-motion");
    const double density=doc->GetContext()->GetDensityIndependentPixelRatio();
    const double window_width=home->GetBox().GetSize().x/density;
    Rml::ElementList animated;home->QuerySelectorAll(animated,"[data-motion]");
    for(auto* e:animated){
        const auto type=e->GetAttribute<Rml::String>("data-motion","");
        const double t=time-e->GetAttribute<double>("data-delay",0);
        double opacity=1,x=0,y=0,sx=1,sy=1;
        if(!reduced){
            if(type=="sd-tw")opacity=.15+.85*alternate(t,3.2);
            else if(type=="sd-halo"){const auto v=alternate(t,6);sx=sy=1+.08*v;opacity=.55+.45*v;}
            else if(type=="sd-cloud1" || type=="sd-cloud2")x=window_width-(window_width+e->GetBox().GetSize().x/density+200)*phase(t,type=="sd-cloud1"?175:275);
            else if(type=="sd-fog1" || type=="sd-fog2")x=-60+140*(type=="sd-fog1"?alternate(t,26):1-alternate(t,34));
            else if(type=="sd-win"){const auto p=phase(t,7);opacity=p<.31?1:p<.33?.35:p<.64?1:p<.70?.15:1;}
            else if(type=="sd-win2"){const auto p=phase(t,11);opacity=p<.40?.2:p<.75?1:.2;}
            else if(type=="sd-candle")opacity=.65+.35*alternate(t,2.4);
            else if(type=="sd-eyes" || type=="sd-eyes2"){
                const auto p=phase(t,type=="sd-eyes"?5:6.5);
                sy=p<.9?1:p<.93?1-.92*ease((p-.9)/.03):p<.96?.08+.92*ease((p-.93)/.03):1;
            }else if(type.rfind("sd-bat",0)==0){
                const int bat=type.back()-'1';
                const double duration[]{16,21,18},middle[]{.5,.55,.5},startx[]{1300,1260,700},starty[]{230,330,120},midx[]{1010,1060,940},midy[]{140,260,70},endx[]{640,760,1300},endy[]{210,300,150},scale[]{1,.7,.55};
                const auto p=phase(t,duration[bat]);const double q=p<middle[bat]?p/middle[bat]:(p-middle[bat])/(1-middle[bat]);
                x=p<middle[bat]?startx[bat]+(midx[bat]-startx[bat])*q:midx[bat]+(endx[bat]-midx[bat])*q;
                y=p<middle[bat]?starty[bat]+(midy[bat]-starty[bat])*q:midy[bat]+(endy[bat]-midy[bat])*q;
                const double fade=bat==0?.06:.08;opacity=std::clamp(std::min(p/fade,(1-p)/fade),0.,1.);
                sx=scale[bat];sy=sx*(1-.65*alternate(time+bat*.1,.32));
            }
        }
        e->SetProperty("opacity",std::to_string(opacity));
        e->SetProperty("transform","translate("+std::to_string(x)+"dp, "+std::to_string(y)+"dp) scale("+std::to_string(sx)+", "+std::to_string(sy)+")");
    }
}
}
