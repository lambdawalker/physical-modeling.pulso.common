// SPDX-License-Identifier: MIT
#pragma once
#include "geometry.hpp"

namespace pm::ui {

// The instrument supplies its colors. Text measurement and rendering belong
// to the backend (e.g. Cairo or the standalone software canvas).
enum Type { regular, bold, mono, title, smallBold, tiny };
inline constexpr int sizes[] = {12, 13, 13, 16, 12, 10};

struct Palette {
    unsigned well, raised, edge, ink, paper, accent;
};

template<Palette colors>
struct Painter {
    virtual void fill(Rect bounds, unsigned color, int radius = 0) = 0;
    // Painters without compositing support can fall back to an opaque fill.
    virtual void tint(Rect bounds,unsigned color,int /*opacity*/){fill(bounds,color);}
    virtual void line(int x, int y, int x2, int y2, unsigned color, double weight = 1.5) = 0;
    virtual void arc(int x,int y,int r,double from,double to,unsigned color,double weight) {
        int steps=std::max(1,int(std::ceil((to-from)*r*.65)));
        int u=x+int(std::lround(r*std::cos(from))),v=y+int(std::lround(r*std::sin(from)));
        for(int i=1;i<=steps;++i){
            double a=from+(to-from)*i/steps;
            int nextX=x+int(std::lround(r*std::cos(a))),nextY=y+int(std::lround(r*std::sin(a)));
            line(u,v,nextX,nextY,color,weight);
            u=nextX;v=nextY;
        }
    }
    // RGB pixels for small cached previews. Backends can upload/blit directly.
    virtual void bitmap(Rect r,const unsigned* pixels){
        for(int y=0;y<r.h;y++)for(int x=0;x<r.w;){int end=x+1;while(end<r.w&&pixels[y*r.w+end]==pixels[y*r.w+x])++end;
            fill({r.x+x,r.y+y,end-x,1},pixels[y*r.w+x]);x=end;}
    }
    virtual int measure(const char* label, Type type) = 0;
    virtual void text(int x, int y, const char* label, unsigned color, Type type = regular) = 0;

    void center(Rect r, const char* label, unsigned color, Type type = smallBold) {
        text(r.cx() - measure(label, type)/2, r.cy() + (sizes[type]+1)/3, label, color, type);
    }
    void right(int x, int y, const char* label, unsigned color, Type type = mono) {
        text(x - measure(label, type), y, label, color, type);
    }
    void frame(Rect r, unsigned color, int radius = 8, unsigned border = colors.edge) {
        fill(r, border, radius);
        fill(r.inset(1), color, std::max(0, radius-1));
    }
    void button(Rect r, const char* label, bool on = false) {
        frame(r, on ? colors.accent : colors.raised, 6, on ? colors.accent : colors.edge);
        center(r, label, on ? colors.ink : colors.paper);
    }
    void track(Track span, int y, int x, unsigned color) {
        fill({span.left-6, y-3, span.right-span.left+12, 6}, colors.well, 3);
        fill({x-7, y-7, 14, 14}, colors.well, 7);
        fill({x-5, y-5, 10, 10}, color, 5);
    }

protected:
    ~Painter() = default;
};

} // namespace pm::ui
