// SPDX-License-Identifier: MIT
#pragma once

#include "controls.hpp"
#include <array>
#include <vector>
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

    // Crop the centered source to the destination aspect ratio. Drawing and
    // hit testing use this exact same rectangle.
    static InstrumentRegion cover(Rect source,Rect bounds){
        const int w=std::clamp(int(std::lround(double(source.h)*bounds.w/bounds.h)),1,source.w);
        const int h=std::clamp(int(std::lround(double(source.w)*bounds.h/bounds.w)),1,source.h);
        return {{source.x+(source.w-w)/2,source.y+(source.h-h)/2,w,h},bounds};
    }

    int localX(int x) const {return source.x+(x-destination.x)*source.w/destination.w;}
    int localY(int y) const {return source.y+(y-destination.y)*source.h/destination.h;}
};

struct InstrumentLayout {
    enum Region { Header, ViewerTools, Viewer, Controls, Footer };
    int width, height;
    bool portrait;
    int panelSplitSpan;
    Rect divider, bottomDivider, viewer, controlsToolbar, controls;
    Rect viewerToolbar;
    std::vector<InstrumentRegion> regions;

    InstrumentLayout(int w,int h,Rect reference,int referenceHeight,Rect viewerTools,Rect viewerContent,
                     double split,double workspace,bool coverScene=true,int footerStart=0,int toolbarHeight=42)
        :width(std::max(w,1)),height(std::max(h,1)),portrait(h>w) {
        const int referenceWidth=reference.x+reference.w;
        const int header=std::min({66,height/5,portrait?reference.y*width/referenceWidth+6:66});
        constexpr int gutter=10;
        toolbarHeight=std::clamp(toolbarHeight,1,std::max(1,height/5));
        const int panelTop=header+toolbarHeight;
        const int searchHeight=std::min(toolbarHeight,42);
        const int minPaneHeight=std::max(1,std::min(120,(height-panelTop-searchHeight-gutter-90)/2));
        const int minBottom=panelTop+(portrait?2*minPaneHeight+gutter+searchHeight:minPaneHeight);
        const int bottom=std::clamp(int(height*workspace),minBottom,std::max(minBottom,height-80));
        bottomDivider={0,bottom,width,gutter};
        if(portrait){
            panelSplitSpan=bottom-panelTop-gutter-searchHeight;
            const int stageHeight=std::clamp(int(panelSplitSpan*split),minPaneHeight,panelSplitSpan-minPaneHeight);
            viewer={16,panelTop,std::max(1,width-24),stageHeight};
            divider={viewer.x,viewer.y+viewer.h,viewer.w,gutter};
            controlsToolbar={viewer.x,divider.y+divider.h,viewer.w,searchHeight};
            const int controlsY=controlsToolbar.y+controlsToolbar.h;
            controls={viewer.x,controlsY,viewer.w,bottom-controlsY};
        }else{
            panelSplitSpan=width;
            const int left=std::clamp(int(width*split),width/4,std::max(width/4,width-std::min(235,width/2)));
            const int right=std::min(width-1,left+gutter);
            divider={left,panelTop,gutter,bottom-panelTop};
            viewer={16,panelTop,std::max(1,left-16),bottom-panelTop};
            controls={right,panelTop,std::max(1,width-right-8),bottom-panelTop};
            controlsToolbar={controls.x,header,controls.w,toolbarHeight};
        }
        const Rect head{0,0,reference.x+reference.w,reference.y};
        const int footerY=footerStart?footerStart:reference.y+reference.h;
        const Rect footer{0,footerY,reference.x+reference.w,referenceHeight-footerY};
        viewerToolbar={viewer.x,header,viewer.w,toolbarHeight};
        auto tools=InstrumentRegion::fit(viewerTools,viewerToolbar.inset(2));
        tools.x=viewer.x+2;
        Rect headBounds{0,0,width,std::max(1,header)};
        Rect footerBounds{0,bottom+gutter,width,std::max(1,height-bottom-gutter)};
        if(portrait){
            headBounds=InstrumentRegion::fit(head,headBounds);
            auto fitted=InstrumentRegion::fit(footer,footerBounds);
            fitted.y=footerBounds.y;
            footerBounds=fitted;
        }
        const auto sceneBounds=viewer.inset(1);
        regions={InstrumentRegion{head,headBounds},
                 InstrumentRegion{viewerTools,tools},
                 coverScene?InstrumentRegion::cover(viewerContent,sceneBounds):
                     InstrumentRegion{viewerContent,InstrumentRegion::fit(viewerContent,sceneBounds)},
                 InstrumentRegion{reference,controls.inset(1)},
                 InstrumentRegion{footer,footerBounds}};
    }

    // Preserve the full-width tab strip above the fixed piano and pad.
    void dockMapRight(){
        const auto [src,dst]=regions[Footer];
        constexpr int pianoY=638, seam=282;
        if(src.y>pianoY||src.w<=seam||dst.w<2)return;
        const int top=(pianoY-src.y)*dst.h/src.h;
        const int left=std::clamp((src.w-seam)*dst.w/src.w,1,dst.w-1);
        regions.pop_back();
        if(top)regions.push_back({{0,src.y,src.w,pianoY-src.y},{dst.x,dst.y,dst.w,top}});
        const int h=src.y+src.h-pianoY;
        regions.push_back({{seam,pianoY,src.w-seam,h},{dst.x,dst.y+top,left,dst.h-top}});
        regions.push_back({{0,pianoY,seam,h},{dst.x+left,dst.y+top,dst.w-left,dst.h-top}});
    }

    void drawPanels(theme::Brush& g) const {
        g.frame(viewerToolbar,theme::well,5);
        g.frame(viewer,theme::well,8);
        g.frame(controls,theme::surface,8);
    }

    void drawDividers(theme::Brush& g) const {
        using namespace theme;
        if(portrait)g.fill({divider.cx()-18,divider.cy()-1,36,3},muted,1);
        else g.fill({divider.cx()-1,divider.cy()-18,3,36},muted,1);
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
    Rect panel,toolbar;
    int count;
    int leadingToolbarWidth=0;
    int columns() const {return std::max(1,(panel.w-24)/128);}
    int rows() const {return std::max(1,(panel.h-8)/108);}
    int lastRow() const {return std::max(0,(count+columns()-1)/columns()-rows());}
    Rect search() const {return {toolbar.x+5+leadingToolbarWidth,toolbar.y+5,std::max(1,toolbar.w-42-leadingToolbarWidth),30};}
    Rect clear() const {return {toolbar.x+toolbar.w-33,toolbar.y+5,26,30};}
    Rect track() const {return {panel.x+panel.w-13,panel.y+8,7,std::max(1,panel.h-16)};}
    Rect thumb(int firstRow) const {
        auto r=track();
        const int height=std::max(1,r.h*rows()/(rows()+lastRow()));
        return {r.x,r.y+(lastRow()?(r.h-height)*firstRow/lastRow():0),r.w,height};
    }
    Rect cell(int slot) const {
        const int w=(panel.w-23)/columns();
        return {panel.x+5+w*(slot%columns()),panel.y+6+108*(slot/columns()),w-4,104};
    }
    Dial dial(int slot,bool variation=false) const {
        const auto r=cell(slot);
        return concentric(r.cx(),r.y+60,std::min(118,r.w-8),variation);
    }
    void draw(theme::Brush& g,const ControlSearch& searchState,bool active,int firstRow) const {
        using namespace theme;
        if(active)g.frame(panel,surface,8);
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

inline void drawDiceButton(theme::Brush& g,Rect button,bool multiple){
    using namespace theme;
    g.button(button,"");
    auto die=[&](int x,int y,bool four){
        g.fill({x-7,y-7,14,14},paper,3);
        g.fill({x-5,y-5,3,3},ink,2);
        g.fill({x+2,y+2,3,3},ink,2);
        if(four){
            g.fill({x+2,y-5,3,3},ink,2);
            g.fill({x-5,y+2,3,3},ink,2);
        }else g.fill({x-1,y-1,3,3},ink,2);
    };
    if(multiple){
        die(button.cx()-6,button.cy()-3,true);
        g.fill({button.cx()-1,button.cy()-5,16,16},ink,3);
        die(button.cx()+6,button.cy()+2,false);
    }else die(button.cx(),button.cy(),false);
}

struct WorkspaceInteraction {
    enum class Handle { None, Width, Height, Scroll };
    Handle handle=Handle::None;
    double split=.58, height=.73;
    double portraitSplit=.58, portraitHeight=.83;
    double splitFor(bool portrait)const{return portrait?portraitSplit:split;}
    double heightFor(bool portrait)const{return portrait?portraitHeight:height;}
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
            case Handle::Width:{
                const int position=layout.portrait?y-layout.viewer.y:x;
                (layout.portrait?portraitSplit:split)=std::clamp(double(position)/layout.panelSplitSpan,.25,.78);
                break;
            }
            case Handle::Height:(layout.portrait?portraitHeight:height)=std::clamp(double(y)/layout.height,.45,.86);break;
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
