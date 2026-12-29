// SPDX-License-Identifier: MIT
#pragma once
#include "instrument_layout.hpp"
#include <chrono>

namespace pm::ui {

// Draw in destination pixels, after compositing the independently scaled panels.
// No timer runs outside a transition. Products opt in with their footer frames.
struct PanelFocus {
    using Clock=std::chrono::steady_clock;
    using Time=Clock::time_point;
    enum Panel { None, Header, Scene, Controls, Tabs, Piano, Pad, Count };
    using Frames=std::array<Rect,Count>;

    void enable(Rect tabs,Rect piano,Rect pad){
        enabled=true;
        footer={tabs,piano,pad};
    }
    bool active()const{return enabled;}
    bool moving()const{return pending;}
    Panel hovered()const{return over;}

    Frames frames(const InstrumentLayout& l)const{
        Frames result{};
        result[Header]=l.regions[InstrumentLayout::Header].destination.inset(2);
        result[Scene]=l.viewer;
        result[Controls]=l.controls;
        // Footer regions can be split and reordered (e.g. map on the right).
        for(size_t i=InstrumentLayout::Footer;i<l.regions.size();++i){
            const auto [source,dest]=l.regions[i];
            for(size_t j=0;j<footer.size();++j){
                const auto r=footer[j];
                if(!source.contains(r.cx(),r.cy())||!r.w||!r.h)continue;
                auto x=[&](int p){return dest.x+int(std::lround(double(p-source.x)*dest.w/source.w));};
                auto y=[&](int p){return dest.y+int(std::lround(double(p-source.y)*dest.h/source.h));};
                result[Tabs+j]={x(r.x),y(r.y),x(r.x+r.w)-x(r.x),y(r.y+r.h)-y(r.y)};
            }
        }
        return result;
    }
    Panel pick(const InstrumentLayout& l,int x,int y)const{
        if(l.viewerToolbar.contains(x,y))return Scene;
        if(l.controlsToolbar.contains(x,y))return Controls;
        const auto bounds=frames(l);
        for(int i=Header;i<Count;++i)if(bounds[i].contains(x,y))return Panel(i);
        return None;
    }
    bool hover(Panel panel,Time now=Clock::now()){
        if(!enabled||panel==over)return false;
        for(auto i:{over,panel}){
            if(i==None)continue;
            auto& f=fade[i];
            f.start=f.amount(now);
            f.since=now;
            f.entering=i==panel;
        }
        over=panel;
        pending=true;
        return true;
    }
    void pulse(Panel target,Time now=Clock::now()){
        if(!enabled||target==None)return;
        hit=target;
        strike=now;
        pending=true;
    }
    void performance(){
        // A musical key without a hovered playing surface belongs to the piano.
        pulse(over==Scene||over==Pad?over:Piano);
    }
    void clear(){over=hit=None;fade={};pending=false;}

    template<class Brush> void draw(Brush& g,const InstrumentLayout& l,Time now=Clock::now()){
        if(!enabled||(!pending&&over==None))return;
        const auto bounds=frames(l);
        const double remaining=std::clamp(1.-seconds(now,strike)/.28,0.,1.);
        if(!remaining)hit=None;
        pending=hit!=None;
        for(int i=Header;i<Count;++i){
            const double level=fade[i].amount(now);
            const double beat=i==hit?remaining*remaining:0;
            pending|=level!=(i==over?1.:0.);
            if(level>0||beat>0)outline(g,bounds[i],level,beat);
        }
    }
private:
    static double seconds(Time now,Time then){return std::chrono::duration<double>(now-then).count();}
    struct Fade {
        Time since{};
        double start=0;
        bool entering=false;
        double amount(Time now)const{
            const double t=std::clamp(seconds(now,since)/(entering?.12:.18),0.,1.);
            return std::lerp(start,entering?1.:0.,t*t*(3-2*t));
        }
    };
    std::array<Fade,Count> fade{};
    std::array<Rect,3> footer{};
    bool enabled=false,pending=false;
    Panel over=None,hit=None;
    Time strike{};

    // Four short translucent strokes, with a soft inner halo. The content,
    // including the 3D scene, remains untouched away from the perimeter.
    template<class Brush> static void outline(Brush& g,Rect r,double level,double beat){
        if(r.w<16||r.h<16)return;
        const int radius=std::min({8,r.w/2,r.h/2});
        auto ring=[&](int inset,unsigned color,double alpha){
            const int opacity=int(std::lround(255*alpha));
            if(!opacity)return;
            const Rect b=r.inset(inset);
            const int rad=radius-inset;
            g.tint({b.x+rad,b.y,b.w-2*rad,1},color,opacity);
            g.tint({b.x+rad,b.y+b.h-1,b.w-2*rad,1},color,opacity);
            g.tint({b.x,b.y+rad,1,b.h-2*rad},color,opacity);
            g.tint({b.x+b.w-1,b.y+rad,1,b.h-2*rad},color,opacity);
            for(int y=0;y<rad;++y){
                const double dy=rad-y-.5;
                const int x=rad-int(std::lround(std::sqrt(rad*rad-dy*dy)));
                // Bridge the horizontal jump near the top of each arc.
                const int end=y?rad-int(std::lround(std::sqrt(rad*rad-(dy+1)*(dy+1)))):rad;
                const int w=std::max(1,end-x);
                for(int py:{b.y+y,b.y+b.h-y-1}){
                    g.tint({b.x+x,py,w,1},color,opacity);
                    g.tint({b.x+b.w-x-w,py,w,1},color,opacity);
                }
            }
        };
        constexpr double glow[]={.94,.64,.14,.065,.025};
        for(int i=0;i<5;++i){
            ring(i,theme::teal,level*glow[i]);
            ring(i,theme::amber,beat*(i<2?1.:i==2?.72:i==3?.34:.13));
        }
    }
};
} // namespace pm::ui
