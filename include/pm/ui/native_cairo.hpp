// SPDX-License-Identifier: MIT
#pragma once
#include "native_workspace.hpp"
#include <cairo.h>

namespace pm::ui {
struct NativeCairoBrush final : theme::Brush {
    cairo_t* c;
    explicit NativeCairoBrush(cairo_t* context):c(context){}
    void color(unsigned rgb,double opacity=1){cairo_set_source_rgba(c,(rgb>>16&255)/255.,(rgb>>8&255)/255.,(rgb&255)/255.,opacity);}
    void fill(Rect r,unsigned rgb,int radius=0)override{
        if(r.w<=0||r.h<=0)return;
        color(rgb);
        const auto rad=std::min(double(radius),.5*std::min(r.w,r.h));
        if(rad<=0)cairo_rectangle(c,r.x,r.y,r.w,r.h);else{
            constexpr double halfPi=1.5707963267948966;
            cairo_new_sub_path(c);cairo_arc(c,r.x+r.w-rad,r.y+rad,rad,-halfPi,0);
            cairo_arc(c,r.x+r.w-rad,r.y+r.h-rad,rad,0,halfPi);
            cairo_arc(c,r.x+rad,r.y+r.h-rad,rad,halfPi,2*halfPi);
            cairo_arc(c,r.x+rad,r.y+rad,rad,2*halfPi,3*halfPi);cairo_close_path(c);
        }cairo_fill(c);
    }
    void tint(Rect r,unsigned rgb,int opacity)override{color(rgb,opacity/255.);cairo_rectangle(c,r.x,r.y,r.w,r.h);cairo_fill(c);}
    void line(int x,int y,int u,int v,unsigned rgb,double w)override{color(rgb);cairo_set_line_width(c,w);cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);cairo_move_to(c,x,y);cairo_line_to(c,u,v);cairo_stroke(c);}
    void arc(int x,int y,int r,double a,double b,unsigned rgb,double w)override{color(rgb);cairo_set_line_width(c,w);cairo_new_sub_path(c);cairo_arc(c,x,y,r,a,b);cairo_stroke(c);}
    void font(Type t){cairo_select_font_face(c,t==mono?"DejaVu Sans Mono":"DejaVu Sans",CAIRO_FONT_SLANT_NORMAL,t==regular?CAIRO_FONT_WEIGHT_NORMAL:CAIRO_FONT_WEIGHT_BOLD);cairo_set_font_size(c,sizes[t]);}
    int measure(const char* s,Type t)override{font(t);cairo_text_extents_t e{};cairo_text_extents(c,s,&e);return int(std::lround(e.x_advance));}
    void text(int x,int y,const char* s,unsigned rgb,Type t)override{font(t);color(rgb);cairo_move_to(c,x,y);cairo_show_text(c,s);}
};

// Render the existing product once at a bounded density, then composite each
// independent region. The source rectangles also define native input mapping.
template<class DrawLegacy> void paintNativeCairo(cairo_t* target,NativeWorkspace& native,const Entry& entry,DrawLegacy draw){
    if(!native.visible){draw(target,native.canvas);return;}
    const auto view=native.rasterView<Canvas<>>();
    auto* surface=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,view.w,view.h);
    auto* source=cairo_create(surface);draw(source,view);cairo_destroy(source);
    NativeCairoBrush brush(target);brush.color(theme::backgroundColor);cairo_paint(target);
    const auto l=native.layout();l.drawPanels(brush);
    for(size_t i=0;i<l.regions.size();++i){
        if(i==InstrumentLayout::Controls&&native.browsing())continue;
        const auto [src,dst]=l.regions[i];
        cairo_save(target);cairo_rectangle(target,dst.x,dst.y,dst.w,dst.h);cairo_clip(target);
        cairo_translate(target,dst.x,dst.y);cairo_scale(target,double(dst.w)/src.w/view.scale(),double(dst.h)/src.h/view.scale());
        cairo_set_source_surface(target,surface,-src.x*view.scale()-view.x(),-src.y*view.scale()-view.y());
        cairo_pattern_set_filter(cairo_get_source(target),CAIRO_FILTER_GOOD);cairo_paint(target);cairo_restore(target);
    }
    cairo_surface_destroy(surface);native.draw(brush,entry);
}
} // namespace pm::ui
