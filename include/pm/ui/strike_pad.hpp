// SPDX-License-Identifier: MIT
#pragma once
#include "hand_surface.hpp"

namespace pm::ui {
// Fit the same position editor beside either piano. A single continuous
// surface may use a descriptive label instead of three area selectors.
struct StrikePad {
    static constexpr Rect frame{16,638,260,146},fire{204,644,60,26};
    static constexpr Rect area(int i){return {28+59*i,644,54,26};}
    static constexpr Dial dial(int i,bool depth=false){return i==2?auditionDial(depth):dockDial(i+1,depth);}
    int part=0,drag=-1;
    Turn turn{};
    void paint(theme::Brush& g,const Entry& input,int first,const HandSurface& surface,
               const char* label=nullptr,const float* a=nullptr,int firstDepth=-1)const{
        using namespace theme;
        g.frame(frame,theme::surface,10);
        if(label)g.center({26,650,170,29},label,teal,bold);
        else for(int i=0;i<3;i++)
            g.button(area(i),surface.areaName(i,false),surface.aim.point.face==i+1);
        g.frame(fire,raised,6,amber);
        g.center(fire,"Strike",amber);
        constexpr const char* names[]={"X","Y"};
        for(int i=0;i<2;i++){
            auto d=dial(i);
            g.center(dockLabel(i+1),names[i],paper);
            if(a)dial(i,true).paint(g,input,firstDepth+i,a[firstDepth+i],0,100,{"%"});
            else d.ring=0;
            d.paint(g,input,first+i,surface.value(i),surface.low(i),surface.high(i),{});
        }
    }
    bool press(int x,int y,bool right,Entry& input,int first,int index,HandSurface& surface){
        for(int i=0;i<2;i++){
            auto d=dial(i);
            if(!d.contains(x,y))continue;
            part=index;
            if(!d.start(input,first+i,x,y)){
                if(right)surface.set(i,HandSurface{}.value(i));
                else{drag=i;turn={y,float(surface.value(i))};}
            }
            return true;
        }
        return false;
    }
    void move(int y,HandSurface* targets)const{
        if(drag>=0)targets[part].set(drag,turn.value(y,HandSurface::low(drag),127));
    }
};
}
