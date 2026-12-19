// SPDX-License-Identifier: MIT
#pragma once
#include "hand_surface.hpp"

namespace pm::ui {
// Fit the same position editor beside either piano. A single continuous
// surface may use a descriptive label instead of three area selectors.
struct StrikePad {
    static constexpr Rect frame{16,638,260,146},fire{204,644,60,26};
    static constexpr Rect area(int i){return {28+59*i,644,54,26};}
    int part=0,drag=-1;
    Turn turn{};
    void paint(theme::Brush& g,const HandSurface& surface,const char* label=nullptr)const{
        using namespace theme;
        g.frame(frame,theme::surface,10);
        if(label)g.center({26,650,170,29},label,teal,bold);
        else for(int i=0;i<3;i++)
            g.button(area(i),surface.areaName(i,false),surface.aim.point.face==i+1);
        g.frame(fire,raised,6,amber);
        g.center(fire,"Strike",amber);
    }
    void move(int y,HandSurface* targets)const{
        if(drag>=0)targets[part].set(drag,turn.value(y,HandSurface::low(drag),127));
    }
};
}
