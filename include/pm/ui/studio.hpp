// SPDX-License-Identifier: MIT
#pragma once
#include "controls.hpp"
#include "../dsp/radial_modes.hpp"
#include "recording_presets.hpp"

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
    StudioPanel(int first,Rect stage,bool compact,float lo,float hi,pm::model::Family family=pm::model::legacy,int firstModel=-1)
        :base(first),view(stage),box{657,72,450,compact?440:503},minZoom(lo),maxZoom(hi){
        options.setup(family,firstModel);
    }
    MicStrip pair()const{
        return {-1,base+fx::microphone,base+fx::distance,base+fx::angle,
                values.get(fx::microphone),values.get(fx::distance),values.get(fx::angle),0,4,120,85};
    }
    Rect launcherOverride{};
    Rect button()const{
        return launcherOverride.w?launcherOverride:Rect{view.x+7,view.y+7,86,26};
    }
    static constexpr Rect close{1033,82,60,27},bypassButton{928,82,98,27};
    enum Page {strip,mics,shape,space,compare};
    static constexpr const char* tabs[]={"Strip","Mics","Shape","Space","Compare"};
    Page page=strip;
    bool secondary=false,tracking=false;
    int bank=0,section=0,recall=0,originX=0,originY=0,orbitId=0;
    float startAz=0,startEl=0;
    const char* message="Choose a section to save or load";
    RecordingPreset memory[fx::Recording::maxSources][2]{};
    int prefix()const{return box.h==440?fx::count:fx::microphone;}
    int global(int i)const{return base+prefix()+i;}
    int local(const MicStrip& m,int i)const{
        return global(int(fx::globalCount)+std::max(m.slot,0)*int(fx::localCount)+i);
    }
    float read(int id)const{return values.get(id-base,prefix());}
    static Rect cell(int n,int i,int y,int h=28){
        if(y==228&&n==5){
            constexpr int edges[]={672,746,812,900,1016,1096};
            return {edges[i],y,edges[i+1]-edges[i]-5,h};
        }
        int w=424/n;return {672+i*w,y,w-5,h};
    }
    static Rect tab(int i){return cell(5,i,117);}
    static constexpr Rect matchButton{815,82,107,27};
    Rect choice(int model,int first)const{return cell(4-first,model-first,page==strip?155:192);}
    Rect pad()const{return {view.x+10,view.y+view.h-146,148,136};}
    // The polar display is independent of the orbital stage camera.
    // Pulling on its trackball moves the physical capsule in local 3D.
    template<class Rig>
    void place(Rig& rig,int index,float primaryAngle,float cm,int model,acoustic::Vec half,
               double units,double clearance,bool physicalDistance=false)const{
        auto s=values.slot[index];
        for(int j=0;j<2;++j){
            auto p=values.place(index,j!=0);
            auto& proxy=rig.pickup[j];proxy.active=p.type()!=0;
            if constexpr(requires { proxy.pattern; }){
                if(physicalDistance){
                    proxy.pattern=p.type();
                    if(!j&&options.enabled(pm::model::sources))proxy.pattern=std::max(1,p.type());
                }else proxy.pattern=(options.instrumentOwned||options.enabled(pm::model::polar))?(j?p.type():std::max(1,p.type())):0;
                proxy.active|=proxy.pattern!=0;
            }
            if(physicalDistance&&!j)proxy.active|=options.enabled(pm::model::sources);
            if(!proxy.active)continue;
            acoustic::Capsule c(p,j?s[fx::angleB]:primaryAngle);
            double distance=j?s[fx::cmB]:cm;
            double radius=physicalDistance?(c.surface(half)+distance)*units:
                c.surface(half)*units+clearance*(.30+.25*std::log(distance/3.));
            auto convert=[](auto v){return decltype(proxy.axis){float(v.x),float(v.y),float(v.z)};};
            proxy.position=convert(c.radial*radius);
            proxy.axis=convert(c.back);proxy.across=convert(c.across);
            proxy.model=j?int(s[fx::modelB]):model;
        }
    }
    // half is the DSP envelope in centimetres; units converts centimetres to
    // the renderer's local coordinates. The rig origin must match that envelope.
    template<class Rig>
    void placePhysical(Rig& rig,int index,float primaryAngle,float cm,int model,
                       acoustic::Vec half,double units)const{
        place(rig,index,primaryAngle,cm,model,half,units,0,true);
    }
    RecordingPreset capture(const MicStrip& m)const{
        RecordingPreset snap;
        int n=0;
        for(int i=0;i<fx::microphone;i++)snap.data[n++]=values.get(i);
        for(float x:values.global)snap.data[n++]=x;
        snap.data[n++]=m.type+m.first;snap.data[n++]=m.distance;snap.data[n++]=m.angle;
        for(float x:values.slot[std::max(0,m.slot)])snap.data[n++]=x;
        snap.valid=true;return snap;
    }
    template<class Write>
    void apply(const MicStrip& m,const RecordingPreset& snap,int scope,Write write){
        auto current=capture(m);
        for(int i=0;i<RecordingPreset::size;i++){
            if(!RecordingPreset::include(i,scope)||current.data[i]==snap.data[i])continue;
            float x=snap.data[i];
            int j=i-RecordingPreset::globals,id=0;
            if(i<fx::microphone)id=base+i;
            else if(j<0)id=global(i-fx::microphone);
            else if(j==0){id=m.model;x=std::clamp(x-m.first,0.f,float(3-m.first));}
            else if(j==1){id=m.cm;x=std::clamp(x,m.minCm,m.maxCm);}
            else if(j==2){id=m.axis;x=std::clamp(x,0.f,m.maxAngle);}
            else id=local(m,j-3);
            if(id>=base){
                auto checked=values;checked.set(id-base,x,prefix());x=checked.get(id-base,prefix());
            }
            write(id,x);
        }
    }
    struct Knob {int id;float v,lo,hi;const char* label;Scale scale;};
    Knob knob(int j,const MicStrip& m)const{
        auto extended=[&](int i,bool part,const char* label=nullptr){
            auto& f=part?fx::strip[i]:fx::extra[i];
            int id=part?local(m,i):global(i);
            return Knob{id,read(id),f.lo,f.hi,label?label:options.instrumentOwned&&i==fx::impulse&&!part?"Room level":f.name,{f.unit,(f.lo==.25f||f.hi==12||f.lo==-24)?1:0}};
        };
        auto original=[&](int i){
            i=std::clamp(i,0,int(fx::count)-1);auto& f=fx::specs[i];
            return Knob{base+i,values.get(i),f.lo,f.hi,i==fx::compression?"Comp":options.instrumentOwned&&i==fx::reverb?"Reverb FX":options.instrumentOwned&&i==fx::decay?"FX tail":f.name,
                {f.unit,i==fx::decay?2:i==fx::tone?1:0}};
        };
        if(page==shape){
            constexpr int list[]={fx::attack,fx::sustain,fx::drive,fx::ceiling,fx::frequency,fx::bandGain,fx::quality};
            return j==7?original(fx::compression):extended(list[std::clamp(j,0,6)],false);
        }
        if(page==space){
            if(j<2)return extended(j?fx::impulse:fx::early,false);
            constexpr int list[]={fx::reverb,fx::decay,fx::echo,fx::timeMs,fx::feedback};
            return original(list[std::clamp(j-2,0,4)]);
        }
        if(page==mics){
            if(j==4||j==5)return extended(j==4?fx::levelA:fx::levelB,true);
            if(j==2||j==3)return extended((secondary?fx::azB:fx::azA)+j-2,true,j==2?"Azimuth":"Elevation");
            if(secondary)return extended(j==0?fx::cmB:fx::angleB,true,j==0?"Distance":"Angle");
        }
        if(j==0)return {m.cm,m.distance,m.minCm,m.maxCm,"Distance",{"cm"}};
        if(j==1)return {m.axis,m.angle,0,m.maxAngle,"Angle",{"deg"}};
        return original(j-2);
    }
    int knobs()const{return page==strip?10:page==shape?8:page==space?7:page==mics?6:0;}
    Dial dial(int j)const{
        int cols=page==strip?5:4,row=j/cols,col=j%cols;
        if(page==space&&row)cols=3;
        int x=672+420*(2*col+1)/(2*cols);
        int y=page==mics?309:page==shape?229:page==space?248:250;
        if(row)y+=page==mics?107:page==space?146:136;
        return {{x-23,y-23,46,46},{x-40,y+25,80,22},{}};
    }
    void globe(theme::Brush& g,const MicStrip& m)const{
        using namespace theme;
        auto area=pad();g.frame(area,well,10);
        int x=area.cx(),y=area.y+61;
        double tau=6.28318530718;
        g.arc(x,y,46,0,tau,edge,1);
        for(int i=0;i<=3;i++){
            double c=std::cos(i*tau/8),s=std::sin(i*tau/8);
            g.line(x-46*c,y-46*s,x+46*c,y+46*s,edge,1);
        }
        int slot=std::max(m.slot,0);
        auto p=values.place(slot,secondary);
        double delta=(secondary?read(local(m,fx::angleB)):m.angle)*acoustic::rad;
        if(p.v[acoustic::reverse])delta+=tau*.5;
        double a=p.v[acoustic::azimuth]*acoustic::rad;
        for(int j=0;j<96;j++){
            auto point=[&](int n){
                double t=n*tau/96;
                double v=acoustic::polar(p.type(),std::cos(t-delta));
                return std::array<double,3>{x+45*std::abs(v)*std::sin(t+a),y-45*std::abs(v)*std::cos(t+a),v};
            };
            auto u=point(j),v=point(j+1);
            g.line(u[0],u[1],v[0],v[1],u[2]<0?amber:teal,1.8);
        }
        g.fill({x-3,y-3,6,6},paper,3);
        double span=std::cos(p.v[acoustic::elevation]*acoustic::rad)*43;
        g.fill({int(x+span*std::sin(a))-4,int(y-span*std::cos(a))-4,9,9},paper,4);
        char t[48];
        std::snprintf(t,sizeof t,"%s   El  %+.0f deg",secondary?"MIC B":"MIC A",p.v[acoustic::elevation]);
        g.center({area.x,area.y+110,area.w,18},t,sand,tiny);
    }
#include "model_panel.inc"
    void paint(theme::Brush& g,const MicStrip& m)const{
        using namespace theme;
        g.button(button(),"Mic + FX",open&&!expanded);
        if(options.base>=0)g.button(modelButton(),"Model + I/O",open&&expanded);
        if(!open)return;
        g.fill(box,backgroundColor);g.frame(box,surface,12);
        char txt[60];
        if(m.slot<0)std::snprintf(txt,sizeof txt,"STUDIO");
        else std::snprintf(txt,sizeof txt,"STUDIO   /   %02d",m.slot+1);
        g.text(674,100,txt,teal,bold);
        bool off=values.get(fx::bypass)>0;
        g.button(matchButton,"Level match",values.global[fx::match]);
        g.button(bypassButton,off?"FX bypassed":"Bypass FX",off);g.button(close,"Close");
        if(expanded){drawModel(g);return;}
        for(int i=0;i<5;i++)g.button(tab(i),tabs[i],page==i);
        auto s=values.slot[std::max(0,m.slot)];
        bool b=page==mics&&secondary;
        int first=b?0:m.first,model=b?int(s[fx::modelB]):std::clamp(int(m.type)+first,first,3);
        auto caption=[&](int y,const char* t){g.center({672,y,420,23},t,sand);};
        if(page==strip||page==mics){
            for(int i=first;i<4;i++)g.button(choice(i,first),fx::models[i],model==i);
        }
        if(page==strip){
            constexpr const char* detail[]={"Uncolored pickup","Focused attack, firm low end",
                                            "Fast transients, open highs","Round attack, warm low mids"};
            caption(186,detail[model]);
            g.fill({840,209,1,88},edge);
            g.center({672,306,168,20},"REVERB",muted,tiny);
            g.center({840,306,252,20},"ECHO",muted,tiny);
            caption(452,values.global[fx::syncNote]?"Echo follows tempo   /   Change sync in Space":"Click a value to type   /   Open Mics for placement");
        }else if(page==mics){
            g.button(cell(3,0,155),"Mic A",!b);g.button(cell(3,1,155),s[fx::polarB]?"Mic B":"Mic B   /   Off",b);
            g.button(cell(3,2,155),"Face away",s[b?fx::backB:fx::backA]);
            for(int i=0;i<5;i++)g.button(cell(5,i,228),b?fx::second[i]:acoustic::patterns[i],s[b?fx::polarB:fx::polarA]==i);
            const char* modes[]={"Mute A","Mute B","Flip B","Align"};
            for(int i=0;i<4;i++)g.button({884+105*(i%2),381+38*(i/2),100,30},modes[i],s[fx::muteA+i]);
            if(s[b?fx::polarB:fx::polarA]){
                globe(g,m);caption(470,"Drag to orbit   /   Shift-drag to change distance");
            }else caption(470,b?"Select a pattern to switch on mic B":"Classic keeps the original pickup   /   Select a polar pattern");
        }else if(page==shape){
            caption(154,"TRANSIENTS    /    SATURATION    /    OUTPUT");
            caption(291,"PARAMETRIC EQ    /    COMPRESSION");
            caption(449,"Limit at 0 dB is off   /   A lower value sets the ceiling");
        }else if(page==space){
            if(options.instrumentOwned){
                g.button(cell(2,0,155),"Synthetic room",!options.enabled(pm::model::customIR));
                g.button(cell(2,1,155),"Imported room",options.enabled(pm::model::customIR));
                if(options.enabled(pm::model::customIR))caption(184,options.v[pm::model::irReady]?"Imported IR active":"Load a WAV in Model / Outputs");
                else for(int i=0;i<4;i++)g.button(cell(4,i,184,22),fx::spaces[i],int(values.global[fx::space])==i);
            }else for(int i=0;i<4;i++)g.button(cell(4,i,155),fx::spaces[i],int(values.global[fx::space])==i);
            caption(300,"ECHO    /    HOST TEMPO");
            for(int i=0;i<6;i++)g.button(cell(6,i,324,24),fx::notes[i],int(values.global[fx::syncNote])==i);
            caption(462,options.instrumentOwned?"ROOM    /    REVERB FX    /    ECHO FX":"Early reflections   /   Synthetic stereo IR   /   Reverb tail");
        }else{
            caption(158,"COMPARE    /    CURRENT SLOT + EFFECTS");
            for(int i=0;i<2;i++)g.button(cell(3,i,190,33),i?"B":"A",bank==i);
            g.button(cell(3,2,190,33),bank?"Copy B to A":"Copy A to B");
            caption(230,"Switch to store the current sound and hear the other take");
            g.fill({674,271,416,1},edge);
            caption(284,"SHARED RECORDING PRESETS");
            for(int i=0;i<4;i++)g.button(cell(4,i,316),RecordingPreset::names[i],section==i);
            for(int i=0;i<3;i++){
                std::snprintf(txt,sizeof txt,"User %d",i+1);g.button(cell(3,i,357),txt,recall==i);
            }
            g.button(cell(2,0,403,32),"Load");g.button(cell(2,1,403,32),"Save");
            caption(451,message);
        }
        for(int j=0;j<knobs();j++){
            auto k=knob(j,m);auto d=dial(j);
            bool mic=page==mics||(page==strip&&j<2);
            unsigned color=mic?teal:off?muted:amber;
            bool synced=k.id==base+fx::timeMs&&values.global[fx::syncNote];
            g.center({d.value.x,d.knob.y-20,80,20},synced?"Synced":k.label,synced?muted:paper);
            d.paint(g,input,k.id,k.v,k.lo,k.hi,k.scale,-1,synced?muted:color);
        }
    }
    void blur(){input.cancel();drag=-1;nav.mode=Navigation::idle;holdRest=captured=tracking=false;}
    template<class Write>
    bool mouse(const MicStrip& m,bool visible,bool threeD,int x,int y,bool press,
               bool middle,bool shift,bool ctrl,Write write){
        if(!press){
            if(middle){bool used=nav.mode!=Navigation::idle;nav.mode=Navigation::idle;return used;}
            if(!captured)return false;
            holdRest=captured=tracking=false;drag=-1;return true;
        }
        if(middle){
            if(!threeD||!view.contains(x,y))return false;
            nav.start(x,y,shift,ctrl);return true;
        }
        if(!visible){blur();open=false;return false;}
        input.cancel();drag=-1;
        if(button().contains(x,y)){open=!open||expanded;expanded=false;captured=true;return true;}
        if(options.base>=0&&modelButton().contains(x,y)){open=!open||!expanded;expanded=true;captured=true;return true;}
        if(!open)return false;
        if(!expanded&&page==mics&&pad().contains(x,y)&&read(local(m,secondary?fx::polarB:fx::polarA))>0){
            captured=true;
            if(shift){
                auto k=knob(0,m);drag=k.id;turn={y,k.v};low=k.lo;high=k.hi;
            }else{
                orbitId=local(m,secondary?fx::azB:fx::azA);
                originX=x;originY=y;startAz=read(orbitId);startEl=read(orbitId+1);tracking=true;
            }
            return true;
        }
        if(!box.contains(x,y)){
            // Leave the processor visible while selecting a slot or auditioning keys.
            if(box.h>440&&y>=box.y+box.h&&y<635)open=false;
            return false;
        }
        captured=true;
        if(close.contains(x,y))open=false;
        else if(bypassButton.contains(x,y))write(base+fx::bypass,1-values.get(fx::bypass));
        else if(matchButton.contains(x,y))write(global(fx::match),1-values.global[fx::match]);
        else if(expanded)modelClick(m,x,y,write);
        else {
            for(int i=0;i<5;i++)if(tab(i).contains(x,y)){page=Page(i);return true;}
            auto hit=[&](int n,int i,int top,int h=28){return cell(n,i,top,h).contains(x,y);};
            bool b=page==mics&&secondary;
            if(page==strip||page==mics){
                int first=b?0:m.first;
                for(int i=first;i<4;i++)if(choice(i,first).contains(x,y))
                    write(b?local(m,fx::modelB):m.model,float(i-first));
            }
            if(page==mics){
                auto toggle=[&](int id){int k=local(m,id);write(k,1-read(k));};
                if(hit(3,0,155))secondary=false;
                if(hit(3,1,155))secondary=true;
                if(hit(3,2,155))toggle(b?fx::backB:fx::backA);
                for(int i=0;i<5;i++)if(hit(5,i,228))write(local(m,b?fx::polarB:fx::polarA),float(i));
                for(int i=0;i<4;i++)if(Rect{884+105*(i%2),381+38*(i/2),100,30}.contains(x,y))
                    toggle(fx::muteA+i);
            }else if(page==space){
                if(options.instrumentOwned){
                    for(int i=0;i<2;i++)if(hit(2,i,155))write(options.base+pm::model::customIR,float(i));
                    if(!options.enabled(pm::model::customIR))for(int i=0;i<4;i++)if(hit(4,i,184,22))write(global(fx::space),float(i));
                }else for(int i=0;i<4;i++)if(hit(4,i,155))write(global(fx::space),float(i));
                for(int i=0;i<6;i++)if(hit(6,i,324,24))write(global(fx::syncNote),float(i));
            }else if(page==compare){
                auto& sounds=memory[std::max(m.slot,0)];
                for(int i=0;i<2;i++)if(hit(3,i,190,33)&&i!=bank){
                    sounds[bank]=capture(m);
                    if(sounds[i].valid)apply(m,sounds[i],RecordingPreset::all,write);
                    bank=i;
                }
                if(hit(3,2,190,33)){sounds[1-bank]=capture(m);message="Copied current sound";}
                for(int i=0;i<4;i++)if(hit(4,i,316)){section=i;message="Choose a user slot";}
                for(int i=0;i<3;i++)if(hit(3,i,357)){recall=i;message="Load or save this slot";}
                if(hit(2,1,403,32))message=capture(m).file(section,recall,true)?"Preset saved":"Unable to save preset";
                if(hit(2,0,403,32)){
                    RecordingPreset p;
                    if(p.file(section,recall,false)){
                        apply(m,p,section,write);message="Preset loaded";
                    }else message="Empty or unreadable preset";
                }
            }
            for(int j=0;j<knobs();j++){
                auto d=dial(j);
                if(!d.contains(x,y))continue;
                auto k=knob(j,m);
                if(k.id==base+fx::timeMs&&values.global[fx::syncNote])break;
                low=k.lo;high=k.hi;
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
        if(holdRest)dragRest(x,y,write);
        if(tracking){
            write(orbitId,std::remainder(startAz+1.5f*(x-originX),360.f));
            write(orbitId+1,std::clamp(startEl+originY-y,-90.f,90.f));
        }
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
