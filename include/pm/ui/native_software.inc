// SPDX-License-Identifier: MIT
#pragma once
// Include after the product's stb/font definitions and software surface.
#include "native_workspace.hpp"
#include "software_surface.inc"
namespace pm::ui {
struct NativeSoftwareBrush final : theme::Brush,SoftwareSurface {
    Face faces[6]={{regularFont,sizes[regular]},{heavyFont,sizes[bold]},
        {monoFont,sizes[mono]},{heavyFont,sizes[title]},{heavyFont,sizes[smallBold]},{heavyFont,sizes[tiny]}};
    void begin(int w,int h){if(screen.data.empty())for(auto& f:faces)f.rebuild(1);screen.resize(w,h);fillRect({0,0,w,h},theme::backgroundColor);}
    void fill(Rect r,unsigned c,int radius=0)override{fillRect(r,c,radius);}
    void tint(Rect r,unsigned c,int opacity)override{tintRect(r,c,opacity);}
    void line(int x,int y,int u,int v,unsigned c,double w)override{stroke(x,y,u,v,c,w);}
    int measure(const char* s,Type t)override{return int(std::lround(faces[t].width(s)));}
    void text(int x,int y,const char* s,unsigned c,Type t)override{drawText(x,y,s,c,faces[t]);}
    Buffer<uint32_t> scaled;
    template<class Surface> void compose(NativeWorkspace& native,Surface& source,const Entry& entry){
        begin(native.canvas.w,native.canvas.h);const auto l=native.layout();l.drawPanels(*this);
        for(size_t i=0;i<l.regions.size();++i){
            if(i==InstrumentLayout::Controls&&native.browsing())continue;
            const auto [src,dst]=l.regions[i];
            if(dst.w<=0||dst.h<=0)continue;
            const int x=source.pixel(src.x),y=source.pixel(src.y);
            Rect crop{x,y,source.pixel(src.x+src.w)-x,source.pixel(src.y+src.h)-y};
            crop.w=std::min(crop.w,source.screen.w-x);crop.h=std::min(crop.h,source.screen.h-y);
            if(crop.w<=0||crop.h<=0)continue;
            resample(source.screen,crop,scaled,dst.w,dst.h);
            for(int row=std::max(0,-dst.y);row<std::min(dst.h,screen.h-dst.y);++row){
                int left=std::max(0,-dst.x),right=std::min(dst.w,screen.w-dst.x);
                if(right>left)std::copy_n(scaled[row]+left,right-left,screen[dst.y+row]+dst.x+left);
            }
        }
        native.draw(*this,entry);
    }
};
} // namespace pm::ui
