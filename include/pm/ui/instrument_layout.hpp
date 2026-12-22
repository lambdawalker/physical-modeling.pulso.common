// SPDX-License-Identifier: MIT
#pragma once

#include "controls.hpp"
#include <array>
#include <cctype>
#include <string>
#include <string_view>

namespace pm::ui {

// Resize independent regions of a fixed-coordinate editor. The same mapping
// is used to paint each region and route pointer events back to the editor.
struct InstrumentRegion {
    Rect source, destination;

    static Rect fit(Rect source, Rect bounds) {
        const double scale=std::min(double(bounds.w)/source.w,double(bounds.h)/source.h);
        const int w=std::max(1,int(std::lround(source.w*scale)));
        const int h=std::max(1,int(std::lround(source.h*scale)));
        return {bounds.cx()-w/2,bounds.cy()-h/2,w,h};
    }

    int localX(int x) const {return source.x+(x-destination.x)*source.w/destination.w;}
    int localY(int y) const {return source.y+(y-destination.y)*source.h/destination.h;}
};

struct InstrumentLayout {
    int width, height;
    Rect divider, bottomDivider, controls;
    std::array<InstrumentRegion,4> regions;

    InstrumentLayout(int w,int h,Rect reference,int referenceHeight,double split,double workspace)
        :width(std::max(w,1)),height(std::max(h,1)) {
        const int header=std::min(66,height/5);
        const int bottom=std::clamp(int(height*workspace),header+12,std::max(header+12,height-80));
        const int left=std::clamp(int(width*split),width/4,std::max(width/4,width-std::min(235,width/2)));
        constexpr int gutter=10;
        const int right=std::min(width-1,left+gutter);
        divider={left,header,gutter,bottom-header};
        bottomDivider={0,bottom,width,gutter};
        controls={right,header,std::max(1,width-right-8),bottom-header};
        const Rect head{0,0,reference.x+reference.w,reference.y};
        const Rect stage{0,reference.y,reference.x,reference.h};
        const Rect footer{0,reference.y+reference.h,reference.x+reference.w,
                          referenceHeight-reference.y-reference.h};
        regions={InstrumentRegion{head,{0,0,width,std::max(1,header)}},
                 InstrumentRegion{stage,InstrumentRegion::fit(stage,{0,header,left,bottom-header})},
                 InstrumentRegion{reference,{right,header,std::max(1,width-right),bottom-header}},
                 InstrumentRegion{footer,{0,bottom+gutter,width,std::max(1,height-bottom-gutter)}}};
    }

    void drawDividers(theme::Brush& g) const {
        using namespace theme;
        g.fill({divider.cx()-1,divider.cy()-18,3,36},muted,1);
        g.fill({bottomDivider.cx()-22,bottomDivider.cy()-1,44,3},muted,1);
    }
};

class ControlSearch {
    std::string query;
    bool hovered=false, automatic=false;
public:
    bool focused=false;
    bool empty() const { return query.empty(); }
    const std::string& value() const { return query; }
    void clear(){query.clear();}
    void focus(){focused=true;automatic=false;}
    void blur(){focused=false;automatic=false;}
    bool point(bool overSearch){
        hovered=overSearch;
        if(!hovered&&automatic){blur();return true;}
        return false;
    }
    bool routeKey(unsigned code,bool modified,bool editing){
        if(modified||editing)return false;
        if(code==27&&(focused||hovered||!empty())){
            clear();
            if(automatic)blur();
            return true;
        }
        if(!focused){
            if(!hovered||code<=32||code>126)return false;
            focused=automatic=true;
        }
        return key(code);
    }
    bool key(unsigned key) {
        if(key==27||key==13){blur();return true;}
        if(key==8){if(!query.empty())query.pop_back();return true;}
        if(key==127){clear();return true;}
        if(key>=32&&key<=126&&query.size()<64)query+=char(key);
        return true;
    }
    bool matches(std::string_view label) const {
        const auto equal=[](unsigned char a,unsigned char b){return std::tolower(a)==std::tolower(b);};
        std::string_view terms=query;
        while(!terms.empty()){
            const auto space=terms.find(' ');
            const auto term=terms.substr(0,space);
            if(!term.empty()&&std::search(label.begin(),label.end(),term.begin(),term.end(),equal)==label.end())
                return false;
            if(space==terms.npos)break;
            terms.remove_prefix(space+1);
        }
        return true;
    }
};

struct ControlGrid {
    Rect panel;
    int count;
    int columns() const {return std::max(1,(panel.w-24)/128);}
    int rows() const {return std::max(1,(panel.h-50)/108);}
    int lastRow() const {return std::max(0,(count+columns()-1)/columns()-rows());}
    Rect search() const {return {panel.x+58,panel.y+7,std::max(1,panel.w-95),30};}
    Rect all() const {return {panel.x+5,panel.y+7,47,30};}
    Rect clear() const {return {panel.x+panel.w-33,panel.y+7,26,30};}
    Rect track() const {return {panel.x+panel.w-13,panel.y+49,7,std::max(1,panel.h-55)};}
    Rect thumb(int firstRow) const {
        auto r=track();
        const int height=std::max(1,r.h*rows()/(rows()+lastRow()));
        return {r.x,r.y+(lastRow()?(r.h-height)*firstRow/lastRow():0),r.w,height};
    }
    Rect cell(int slot) const {
        const int w=(panel.w-23)/columns();
        return {panel.x+5+w*(slot%columns()),panel.y+47+108*(slot/columns()),w-4,104};
    }
    Dial dial(int slot,bool variation=false) const {
        const auto r=cell(slot);
        return concentric(r.cx(),r.y+60,std::min(118,r.w-8),variation);
    }
    void draw(theme::Brush& g,const ControlSearch& searchState,bool active,int firstRow) const {
        using namespace theme;
        g.frame(panel,surface,8);
        g.button(all(),"All",active);
        auto field=search();
        g.frame(field,well,5,searchState.focused?teal:edge);
        std::string visible=searchState.value();
        while(!visible.empty()&&g.measure(visible.c_str(),regular)>field.w-14)visible.erase(0,1);
        const char* label=searchState.empty()?(searchState.focused?"Type to search":"Search controls"):visible.c_str();
        g.text(field.x+7,field.cy()+4,label,searchState.empty()?muted:paper);
        if(!searchState.empty())g.button(clear(),"×");
        if(active&&lastRow()){
            g.fill(track(),0x151a1d,3);
            g.fill(thumb(firstRow),0x546063,3);
        }
    }
};

struct WorkspaceInteraction {
    enum class Handle { None, Width, Height, Scroll };
    Handle handle=Handle::None;
    double split=.58, height=.73;
    int firstRow=0;
    ControlSearch search;
    bool all=true;

    bool browsing() const {return all||!search.empty();}

    bool beginResize(const InstrumentLayout& layout,int x,int y){
        if(layout.divider.contains(x,y))handle=Handle::Width;
        else if(layout.bottomDivider.contains(x,y))handle=Handle::Height;
        else return false;
        return true;
    }
    bool move(const InstrumentLayout& layout,const ControlGrid& grid,int x,int y){
        switch(handle){
            case Handle::Width:split=std::clamp(double(x)/layout.width,.25,.78);break;
            case Handle::Height:height=std::clamp(double(y)/layout.height,.45,.86);break;
            case Handle::Scroll:{
                const auto track=grid.track();
                firstRow=std::clamp(int(std::lround(double(y-track.y)*grid.lastRow()/track.h)),0,grid.lastRow());
                break;
            }
            case Handle::None:return false;
        }
        return true;
    }

    void scroll(const ControlGrid& grid,double steps){
        if(steps)firstRow=std::clamp(firstRow+(steps>0?-1:1),0,grid.lastRow());
    }
};

} // namespace pm::ui
