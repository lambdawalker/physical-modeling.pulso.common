// SPDX-License-Identifier: MIT
#pragma once
#include "controls.hpp"
#include <chrono>
#include <string>

namespace pm::ui {
// Track in window pixels. Resolve the target only after the pointer settles,
// so a sweep over a playing surface never needs a layout or string lookup.
struct Tooltip {
    using Clock=std::chrono::steady_clock;
    static constexpr auto delay=std::chrono::milliseconds(420);
    // Standard stage switches. Products choose their actual button order.
    enum Switch { View, Vibration, Hands, Microphones, Sticks };
    static const char* action(Switch control,bool on){
        switch(control){
        case View:return on?"Switch to 2D surface":"Show 3D instrument";
        case Vibration:return on?"Disable vibration animation":"Enable vibration animation";
        case Hands:return on?"Hide hands":"Show hands";
        case Microphones:return on?"Hide microphones":"Show microphones";
        case Sticks:return on?"Hide sticks":"Show sticks";
        }
        return "";
    }
    bool enabled=false;
    bool visible()const{return !label.empty();}
    void dismiss(){
        changed|=visible();
        label.clear();
        waiting=false;
    }
    void move(int x,int y,Clock::time_point now=Clock::now()){
        if(!enabled)return;
        if(x>=0&&y>=0&&(waiting||visible())&&std::abs(x-px)<=3&&std::abs(y-py)<=3)return;
        dismiss();
        px=x;py=y;since=now;
        waiting=x>=0&&y>=0;
    }
    template<class Resolve> bool update(Resolve resolve,Clock::time_point now=Clock::now()){
        if(waiting&&now-since>=delay){
            waiting=false;
            label=resolve(px,py);
            changed|=visible();
        }
        bool repaint=changed;
        changed=false;
        return repaint;
    }
    static Rect bounds(int x,int y,int textWidth,int w,int h){
        int width=std::min(textWidth+22,w-12);
        return {std::clamp(x+12,6,w-width-6),std::clamp(y+48<h?y+16:y-37,6,h-35),width,29};
    }
    void paint(theme::Brush& g,int w,int h,int x,int y)const{
        if(!visible()||w<60||h<48)return;
        using namespace theme;
        auto r=bounds(x,y,g.measure(label.c_str(),smallBold),w,h);
        g.frame(r,0x202a2e,6,0x688a88);
        g.center(r,label.c_str(),paper,smallBold);
    }
    void paint(theme::Brush& g,Canvas<> canvas,bool windowPixels)const{
        if(windowPixels)paint(g,canvas.w,canvas.h,px,py);
        else paint(g,Canvas<>::width,Canvas<>::height,canvas.localX(px),canvas.localY(py));
    }
private:
    int px=-1,py=-1;
    bool waiting=false,changed=false;
    Clock::time_point since{};
    std::string label;
};
}
