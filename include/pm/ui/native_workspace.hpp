// SPDX-License-Identifier: MIT
#pragma once
#include "panel_focus.hpp"
#include "tooltip.hpp"
#include <vector>
#include <utility>

namespace pm::ui {

// Product adapters provide parameter values and labels. The workspace owns
// search, grid layout, hit testing, pointer capture and drag lifecycle.
struct NativeControl {
    int id=-1, variation=-1, cc=-1, variationCC=-1;
    std::string label, terms, choice; // Optional named value (e.g. Auto).
    float value=0, low=0, high=1, initial=0, amount=0;
    Scale scale{};
    bool assignable=true, discrete=false;
};

struct NativeWorkspace {
    static constexpr int minimumWidth=560, minimumHeight=520;
    Canvas<> canvas{1120,800};
    // Only store camera coordinates. A pose also contains live instrument
    // state, which must survive a rotation or a temporary modal editor.
    struct Camera {
        double yaw=0,pitch=0,zoom=1,x=0,y=0;
        bool mode=false;
        template<class Pose> void pan(Pose& p,bool save){
            if constexpr(requires{p.pan.x;p.pan.y;}){
                if(save){x=p.pan.x;y=p.pan.y;}
                else {p.pan.x=x;p.pan.y=y;}
            }
        }
    } landscape;
    bool portraitCamera=false;
    // Kits expose either a focus flag or its inverse (rack). Do not
    // re-apply focus on every frame or override manual camera changes.
    template<class Pose> bool orient(Pose& pose,bool* mode=nullptr,bool focused=true){
        const bool portrait=canvas.h>canvas.w;
        if(!visible||portrait==portraitCamera)return false;
        portraitCamera=portrait;
        if(portrait){
            landscape={pose.yaw,pose.pitch,pose.zoom,0,0,mode&&*mode};
            landscape.pan(pose,true);
            if(mode)*mode=focused;
        }else{
            pose.yaw=landscape.yaw;pose.pitch=landscape.pitch;pose.zoom=landscape.zoom;
            landscape.pan(pose,false);
            if(mode)*mode=landscape.mode;
        }
        return true;
    }
    Rect controlsSource, toolsSource, stageSource;
    int footerStart=0, toolbarHeight=42;
    bool visible=true, randomize=false, mapRight=false, coverScene=false;
    WorkspaceInteraction state;
    PanelFocus focus;
    Tooltip tooltip;
    const char* randomizeOne="Randomize selected instrument";
    const char* randomizeAll="Randomize all instruments";
    template<class Lookup>bool updateTooltip(Lookup product){
        return tooltip.update([&](int x,int y)->std::string{
            if(visible){
                auto l=layout();
                if(l.controlsToolbar.contains(x,y)){
                    if(randomize&&diceButton(l,false).contains(x,y))return randomizeOne;
                    if(randomize&&diceButton(l,true).contains(x,y))return randomizeAll;
                    if(!state.search.empty()&&grid(l).clear().contains(x,y))return "Clear search";
                    return {};
                }
                if(browsing()&&l.controls.contains(x,y))return {};
            }
            auto [u,v]=point(x,y);
            return product(u,v);
        });
    }
    std::vector<NativeControl> catalog;
    std::vector<size_t> filtered;
    int drag=-1, capturedRegion=-1, pressedControl=-1;
    Turn turn;
    float dragLow=0,dragHigh=1;
    bool performanceHeld[128]{}, searchHeld[128]{};
    bool dragActive()const{return drag>=0;}
    bool browsing()const{return state.browsing();}

    NativeWorkspace(Rect controls,Rect tools,Rect scene,int footer=0,int toolbar=42,bool dice=false)
        :controlsSource(controls),toolsSource(tools),stageSource(scene),footerStart(footer),toolbarHeight(toolbar),randomize(dice){
        if(footerStart>0)state.height=std::clamp(double(footerStart)/Canvas<>::height,.73,.8);
    }
    InstrumentLayout layout()const{
        const bool portrait=canvas.h>canvas.w;
        // Fit the complete playable surface. Product picking remains in its
        // original projection, including flat strike surfaces and tools.
        InstrumentLayout result{canvas.w,canvas.h,controlsSource,Canvas<>::height,toolsSource,stageSource,
                state.splitFor(portrait),state.heightFor(portrait),coverScene,footerStart,toolbarHeight};
        if(mapRight)result.dockMapRight();
        return result;
    }
    double density()const{
        if(!visible)return canvas.scale();
        auto l=layout();
        double d=canvas.scale();
        for(auto r:l.regions)d=std::max({d,double(r.destination.w)/r.source.w,double(r.destination.h)/r.source.h});
        return std::clamp(std::ceil(d*1.25*4)/4,.5,2.);
    }
    template<class View> View rasterView()const{
        const auto d=density();
        return {std::max(1,int(std::lround(View::width*d))),std::max(1,int(std::lround(View::height*d)))};
    }
    void setView(Canvas<> c,bool active){if(c.w!=canvas.w||c.h!=canvas.h)tooltip.dismiss();canvas=c;visible=active&&c.w>=minimumWidth&&c.h>=minimumHeight;if(!visible){focus.clear();state.search.point(false);state.search.blur();}}
    std::pair<int,int> point(int x,int y,bool capture=false)const{
        if(!visible)return {canvas.localX(x),canvas.localY(y)};
        const auto l=layout();
        if(capture&&capturedRegion>=0){const auto& r=l.regions[capturedRegion];return {r.localX(x),r.localY(y)};}
        for(const auto& r:l.regions)if(r.destination.contains(x,y))return {r.localX(x),r.localY(y)};
        return {-1,-1};
    }
    void capture(int x,int y){
        capturedRegion=-1;if(!visible)return;
        auto l=layout();for(int i=0;i<int(l.regions.size());++i)
            if(l.regions[i].destination.contains(x,y)){capturedRegion=i;break;}
    }
    void release(){drag=-1;capturedRegion=-1;pressedControl=-1;state.handle=WorkspaceInteraction::Handle::None;}
    void blur(){tooltip.dismiss();release();focus.clear();state.search.blur();state.search.point(false);std::fill_n(performanceHeld,128,false);std::fill_n(searchHeld,128,false);}
    bool focusedPointer(int x,int y){
        tooltip.move(x,y);
        if(!visible)return state.search.point(false);
        const auto l=layout();
        const bool changed=state.search.point(l.controls.contains(x,y)||l.controlsToolbar.contains(x,y));
        if(focus.active()&&focus.hover(focus.pick(l,x,y)))return true;
        return changed;
    }
    bool key(unsigned k,bool modified,bool find,Entry& entry){
        if(!visible)return false;
        if(find){entry.cancel();state.search.focus();}
        else if(!state.search.routeKey(k,modified,entry.active()))return false;
        state.firstRow=0;return true;
    }
    bool routeKey(unsigned k,bool pressed,bool modified,bool find,Entry& entry){
        if(pressed)tooltip.dismiss();
        const unsigned code=k<128?unsigned(std::tolower(int(k))):128;
        if(!pressed){
            const bool used=code<128&&searchHeld[code];
            if(code<128){performanceHeld[code]=false;searchHeld[code]=false;}
            return used;
        }
        if(code<128&&performanceHeld[code])return false;
        if(key(k,modified,find,entry)){
            if(code>=128||!searchHeld[code])focus.pulse(PanelFocus::Controls);
            if(code<128)searchHeld[code]=true;
            return true;
        }
        if(visible&&!modified&&!entry.active()&&code<128)performanceHeld[code]=true;
        return false;
    }
    void add(NativeControl c){
        if(c.id<0||c.label.empty()||!std::isfinite(c.low)||!std::isfinite(c.high)||c.high<=c.low)return;
        auto it=std::find_if(catalog.begin(),catalog.end(),[&](const auto& old){return old.id==c.id;});
        if(it!=catalog.end()){it->terms+=' ';it->terms+=c.terms;}
        else {c.terms=c.label+' '+c.terms;catalog.push_back(std::move(c));}
    }
    void filter(){filtered.clear();for(size_t i=0;i<catalog.size();++i)if(state.search.matches(catalog[i].terms))filtered.push_back(i);}
    ControlGrid grid(const InstrumentLayout& l)const{return {l.controls,l.controlsToolbar,int(filtered.size()),randomize?144:footerStart>=638?116:54};}
    Rect allButton(const InstrumentLayout& l)const{return {l.controlsToolbar.x+5,l.controlsToolbar.y+5,48,30};}
    Rect panelsButton(const InstrumentLayout& l)const{return {l.controlsToolbar.x+57,l.controlsToolbar.y+5,60,30};}
    Rect diceButton(const InstrumentLayout& l,bool all)const{return {l.controlsToolbar.x+(all?95:59),l.controlsToolbar.y+5,all?44:32,30};}
    static Dial dial(const ControlGrid& g,int slot,const NativeControl& c,bool variation=false){
        auto d=g.dial(slot,variation);
        if(!variation&&c.variation<0){d.ring=0;d.value.w*=2;d.cc={d.knob.cx()-31,d.cc.y,62,d.cc.h};}
        if(!variation&&!c.assignable)d.cc={};
        return d;
    }
    void draw(theme::Brush& g,const Entry& entry){
        const auto l=layout();
        drawControls(g,entry,l);
        focus.draw(g,l);
        tooltip.paint(g,canvas,true);
    }
    void drawControls(theme::Brush& g,const Entry& entry,const InstrumentLayout& l){
        using namespace theme;
        filter();const auto cells=grid(l);
        state.firstRow=std::clamp(state.firstRow,0,cells.lastRow());
        l.drawDividers(g);cells.draw(g,state.search,browsing(),state.firstRow);
        g.button(allButton(l),"All",state.all);
        if(!randomize&&footerStart>=638)g.button(panelsButton(l),"Panels",!state.all);
        if(randomize){drawDiceButton(g,diceButton(l,false),false);drawDiceButton(g,diceButton(l,true),true);}
        if(!browsing())return;
        if(filtered.empty()){g.center({cells.panel.x,cells.panel.y+8,cells.panel.w,32},"No matching controls",sand);return;}
        for(int i=0;i<cells.columns()*cells.rows();++i){
            const size_t index=state.firstRow*cells.columns()+i;if(index>=filtered.size())break;
            const auto& c=catalog[filtered[index]];auto r=cells.cell(i);
            auto label=c.label;while(!label.empty()&&g.measure(label.c_str(),smallBold)>r.w-8)label.pop_back();
            g.center({r.x,r.y+2,r.w,19},label.c_str(),paper);
            auto d=dial(cells,i,c);
            if(c.discrete){
                auto value=c.choice.empty()?std::to_string(int(std::lround(c.value))):c.choice;
                while(!value.empty()&&g.measure(value.c_str(),smallBold)>r.w-24)value.pop_back();
                g.button({r.x+8,r.y+34,r.w-16,30},value.c_str());
                if(c.assignable){auto cc=d.cc;cc.y+=49;entry.badge(g,cc,c.id,c.cc);}
            }else{
                d.paint(g,entry,c.id,c.value,c.low,c.high,c.scale,c.cc);
                if(!c.choice.empty()){
                    g.fill(d.value,surface);
                    if(entry.editing(c.id,Entry::Value))entry.field(g,d.value,c.choice.c_str(),amber);
                    else g.center(d.value,c.choice.c_str(),amber,mono);
                }
                if(c.variation>=0)dial(cells,i,c,true).paint(g,entry,c.variation,c.amount,0,100,{"%"},c.variationCC,teal);
            }
        }
    }
    template<class Write,class Randomize> bool press(int x,int y,bool right,Entry& entry,Write write,Randomize random){
        pressedControl=-1;focusedPointer(x,y);tooltip.dismiss();if(!visible)return false;
        const auto l=layout();if(state.beginResize(l,x,y)){entry.cancel();return true;}
        filter();const auto cells=grid(l);
        if(cells.search().contains(x,y)){entry.cancel();state.search.focus();return true;}
        state.search.blur();
        if(allButton(l).contains(x,y)||(!randomize&&footerStart>=638&&panelsButton(l).contains(x,y))){
            entry.cancel();state.all=true;
            if(!randomize&&footerStart>=638&&panelsButton(l).contains(x,y))state.all=false;
            state.search.clear();state.firstRow=0;return true;
        }
        if(randomize&&(diceButton(l,false).contains(x,y)||diceButton(l,true).contains(x,y))){entry.cancel();random(diceButton(l,true).contains(x,y));return true;}
        if(!state.search.empty()&&cells.clear().contains(x,y)){state.search.clear();state.firstRow=0;return true;}
        if(!browsing()||!l.controls.contains(x,y))return false;
        entry.cancel();state.firstRow=std::clamp(state.firstRow,0,cells.lastRow());
        if(cells.lastRow()&&cells.track().contains(x,y)){state.handle=WorkspaceInteraction::Handle::Scroll;state.move(l,cells,x,y);return true;}
        for(int i=0;i<cells.columns()*cells.rows();++i){
            size_t index=state.firstRow*cells.columns()+i;if(index>=filtered.size())break;if(!cells.cell(i).contains(x,y))continue;
            const auto& c=catalog[filtered[index]];auto d=dial(cells,i,c);
            if(c.discrete){pressedControl=c.id;auto cc=d.cc;cc.y+=49;
                if(c.assignable&&cc.contains(x,y)){entry.begin(c.id,Entry::Controller);return true;}
                if(Rect{cells.cell(i).x+8,cells.cell(i).y+34,cells.cell(i).w-16,30}.contains(x,y)){
                    float next=c.value+(right?-1:1);write(c.id,next>c.high?c.low:next<c.low?c.high:next);
                }return true;
            }
            bool outer=c.variation>=0&&dial(cells,i,c,true).contains(x,y);
            if(outer)d=dial(cells,i,c,true);else if(!d.contains(x,y))return true;
            const int target=outer?c.variation:c.id;pressedControl=target;
            if(d.start(entry,target,x,y,outer?Scale{"%"}:c.scale))return true;
            if(right){write(target,outer?0:c.initial);return true;}
            drag=target;turn={y,outer?c.amount:c.value};dragLow=outer?0:c.low;dragHigh=outer?100:c.high;return true;
        }
        return true;
    }
    template<class Write>bool move(int x,int y,Write write){
        if(state.move(layout(),grid(layout()),x,y))return true;
        if(drag>=0){write(drag,turn.value(y,dragLow,dragHigh));return true;}return false;
    }
    bool scroll(int x,int y,double delta){auto l=layout();if(!visible||!browsing()||!l.controls.contains(x,y)||!delta)return false;
        if(!dragActive())state.scroll(grid(l),delta);
        return true;}
    template<class Write>bool scroll(int x,int y,double delta,bool control,bool shift,Write write){
        const auto l=layout();
        if(!visible||!browsing()||!l.controls.contains(x,y)||!delta)return false;
        if(!control)return scroll(x,y,delta);
        if(dragActive())return true;
        filter();const auto cells=grid(l);
        state.firstRow=std::clamp(state.firstRow,0,cells.lastRow());
        for(int i=0;i<cells.columns()*cells.rows();++i){
            const size_t index=state.firstRow*cells.columns()+i;if(index>=filtered.size())break;
            if(!cells.cell(i).contains(x,y))continue;
            const auto& c=catalog[filtered[index]];
            if(c.discrete){if(!shift)write(c.id,std::clamp(c.value+(delta>0?1.f:-1.f),c.low,c.high));}
            else if(shift){if(c.variation>=0)write(c.variation,std::clamp(c.amount+float(delta),0.f,100.f));}
            else write(c.id,std::clamp(c.value+float(delta)*(c.high-c.low)/100,c.low,c.high));
            break;
        }
        return true;
    }
};
} // namespace pm::ui
