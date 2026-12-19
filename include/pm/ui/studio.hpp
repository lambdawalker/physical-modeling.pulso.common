// SPDX-License-Identifier: MIT
#pragma once
#include "controls.hpp"
#include "../dsp/studio.hpp"

namespace pm::ui {
namespace fx=pm::dsp::studio;

// Keep mouse gestures out of the note, contact and mic-placement paths.
// The host translates its own mouse buttons and modifier bits.
struct Navigation {
    enum Mode { idle,orbit,pan,zoom } mode=idle;
    int x=0,y=0;
    void start(int u,int v,bool shift,bool ctrl){
        x=u;y=v;mode=ctrl?zoom:shift?pan:orbit;
    }
    template<class Pose>
    bool move(Pose& p,int u,int v,Rect view,float minZoom,float maxZoom){
        if(mode==idle)return false;
        float dx=float(u-x),dy=float(v-y);
        x=u;y=v;
        if(mode==orbit){
            p.yaw=std::remainder(p.yaw+.010f*dx,6.2831853f);
            p.pitch=std::clamp(p.pitch+.008f*dy,-1.50f,1.50f);
        }else if(mode==zoom){
            p.zoom=std::clamp(p.zoom*std::exp(-.008f*dy),minZoom,maxZoom);
        }else{
            p.pan.x=std::clamp(p.pan.x+dx,-.48f*view.w,.48f*view.w);
            p.pan.y=std::clamp(p.pan.y-dy,-.48f*view.h,.48f*view.h);
        }
        return true;
    }
};

struct MicStrip {
    int slot,model,cm,axis;
    float type,distance,angle;
    int first=0;
    float minCm=3,maxCm=150,maxAngle=90;
};

// A view over existing per-slot parameters or the pair's global input.
// Only the effects are mirrored here for all instruments.
struct StudioPanel {
    fx::Settings values;
    const int base;
    const Rect view,box;
    const float minZoom,maxZoom;
    bool open=false,captured=false;
    Navigation nav;
    Entry input;
    Turn turn;
    int drag=-1;
    float low=0,high=0;
    StudioPanel(int first,Rect stage,bool compact,float lo,float hi)
        :base(first),view(stage),box{657,72,450,compact?440:503},minZoom(lo),maxZoom(hi){}
    MicStrip pair()const{
        return {-1,base+fx::microphone,base+fx::distance,base+fx::angle,
                values.get(fx::microphone),values.get(fx::distance),values.get(fx::angle),0,4,120,85};
    }
    Rect button()const{return {view.x+7,view.y+7,86,26};}
    static constexpr Rect close{1033,82,60,27},bypassButton{928,82,98,27};
    Rect choice(int model,int first)const{
        int w=424/(4-first);
        return {672+(model-first)*w,119,w-5,31};
    }
    struct Knob {int id;float v,lo,hi;const char* label;Scale scale;};
    Knob knob(int j,const MicStrip& m)const{
        if(j==0)return {m.cm,m.distance,m.minCm,m.maxCm,"Distance",{"cm"}};
        if(j==1)return {m.axis,m.angle,0,m.maxAngle,"Angle",{"deg"}};
        constexpr int fields[]={fx::highpass,fx::tone,fx::compression,fx::reverb,fx::decay,fx::echo,fx::timeMs,fx::feedback};
        int i=fields[j-2];auto s=fx::specs[i];
        return {base+i,values.get(i),s.lo,s.hi,i==fx::compression?"Comp":s.name,
                {s.unit,i==fx::decay?2:i==fx::tone?1:0}};
    }
    Dial dial(int j)const{
        int x=714+84*(j%5),y=245+(j/5)*(box.h==440?139:166);
        return {{x-26,y-26,52,52},{x-39,y+28,78,23},{}};
    }
    void paint(theme::Brush& g,const MicStrip& m)const{
        using namespace theme;
        g.button(button(),"Mic + FX",open);
        if(!open)return;
        g.fill(box,backgroundColor);
        g.frame(box,surface,12);
        char titleText[48];
        if(m.slot<0)std::snprintf(titleText,sizeof titleText,"MIC   /   INSTRUMENT");
        else std::snprintf(titleText,sizeof titleText,"MIC   /   SLOT %02d",m.slot+1);
        g.text(674,100,titleText,teal,bold);
        bool off=values.get(fx::bypass)>0;
        g.button(bypassButton,off?"FX bypassed":"Bypass FX",off);
        g.button(close,"Close");
        int model=std::clamp(int(m.type)+m.first,m.first,3);
        for(int i=m.first;i<4;i++)g.button(choice(i,m.first),fx::models[i],model==i);
        constexpr const char* detail[]={"Uncolored pickup","Focused attack, firm low end",
                                        "Fast transients, open highs","Round attack, warm low mids"};
        g.center({672,153,420,24},detail[model],sand);
        g.fill({674,184,416,1},edge);
        int row=dial(5).knob.cy();
        g.fill({840,196,1,105},edge);
        g.fill({840,row-53,1,106},edge);
        g.center({672,303,168,row-358},"REVERB",muted,tiny);
        g.center({840,303,252,row-358},"ECHO",muted,tiny);
        for(int j=0;j<10;j++){
            auto k=knob(j,m);auto d=dial(j);
            unsigned color=j<2?teal:off?muted:amber;
            g.center({d.value.x,d.knob.y-24,78,22},k.label,paper);
            d.paint(g,input,k.id,k.v,k.lo,k.hi,k.scale,-1,color);
        }
        g.center({667,box.y+box.h-47,430,30},
                 off?"FX bypassed    /    Microphones remain active":"FX apply to all slots    /    Click a value to type",muted);
    }
    void blur(){input.cancel();drag=-1;nav.mode=Navigation::idle;captured=false;}
    template<class Write>
    bool mouse(const MicStrip& m,bool visible,bool threeD,int x,int y,bool press,
               bool middle,bool shift,bool ctrl,Write write){
        if(!press){
            if(middle){bool used=nav.mode!=Navigation::idle;nav.mode=Navigation::idle;return used;}
            if(!captured)return false;
            captured=false;drag=-1;return true;
        }
        if(middle){
            if(!threeD||!view.contains(x,y))return false;
            nav.start(x,y,shift,ctrl);return true;
        }
        if(!visible){blur();open=false;return false;}
        input.cancel();drag=-1;
        if(button().contains(x,y)){open=!open;captured=true;return true;}
        if(!open)return false;
        if(!box.contains(x,y)){
            // Leave the processor visible while selecting a slot or auditioning keys.
            if(box.h>440&&y>=box.y+box.h&&y<635)open=false;
            return false;
        }
        captured=true;
        if(close.contains(x,y))open=false;
        else if(bypassButton.contains(x,y))write(base+fx::bypass,1-values.get(fx::bypass));
        else {
            for(int i=m.first;i<4;i++)if(choice(i,m.first).contains(x,y))write(m.model,float(i-m.first));
            for(int j=0;j<10;j++){
                auto d=dial(j);
                if(!d.contains(x,y))continue;
                auto k=knob(j,m);low=k.lo;high=k.hi;
                if(!d.start(input,k.id,x,y,k.scale)){drag=k.id;turn={y,k.v};}
                break;
            }
        }
        return true;
    }
    template<class Pose,class Write>
    bool move(Pose& pose,int x,int y,Write write){
        if(nav.move(pose,x,y,view,minZoom,maxZoom))return true;
        if(!captured)return false;
        if(drag>=0)write(drag,turn.value(y,low,high));
        return true;
    }
    template<class Pose,class Write>
    bool key(Pose& pose,bool threeD,bool home,unsigned c,Write write){
        if(input.active())return input.key(c,[&](int id,float v){write(id,std::clamp(v,low,high));},[](int,int){});
        if(c==27&&open){blur();open=false;return true;}
        if(home&&threeD){pose.resetView();nav.mode=Navigation::idle;return true;}
        return false;
    }
};
} // namespace pm::ui
