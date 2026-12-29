// SPDX-License-Identifier: MIT
#include "pm/ui/native_workspace.hpp"
#include <cassert>

int main(){
    using namespace pm::ui;
    {
        using namespace std::chrono_literals;
        Tooltip tip;
        auto t=Tooltip::Clock::now();
        int queries=0;
        auto label=[&](int x,int y){++queries;return x==1090&&y==780?"Play selected point":"";};
        tip.move(1090,780,t);
        assert(!tip.update(label,t+500ms)&&!queries);
        tip.enabled=true;
        tip.move(1090,780,t);
        assert(!tip.update(label,t+300ms)&&!queries);
        assert(tip.update(label,t+450ms)&&tip.visible()&&queries==1);
        assert(!tip.update(label,t+600ms)&&queries==1);
        tip.move(400,200,t+700ms);
        assert(tip.update(label,t+710ms)&&!tip.visible());
        tip.dismiss();
        assert(!tip.update(label,t+2s)&&queries==1);
        auto r=Tooltip::bounds(1090,780,180,1120,800);
        assert(r.y+r.h<780&&r.x+r.w<1120);
        Slots slots{{446,10,659,46},7,7};
        assert(!*slots.tooltip(slots.cell(0).cx(),24,3));
        assert(*slots.tooltip(slots.cell(3).cx(),24,3));
    }
    const Rect reference{650,66,470,520};
    constexpr Rect tools{16,84,628,42}, viewer{28,135,604,376};
    // Both renderers share the same destination-pixel border pass.
    {
        using F=PanelFocus;
        using namespace std::chrono_literals;
        struct Probe {
            int pixels=0,maxOpacity=0;
            unsigned lastColor=0;
            void tint(Rect r,unsigned color,int opacity){
                pixels+=r.w*r.h;
                maxOpacity=std::max(opacity,maxOpacity);
                lastColor=color;
            }
        };
        NativeWorkspace host{reference,tools,viewer,584};
        host.mapRight=true;
        assert(!host.focus.active());
        host.focus.enable({16,584,1088,42},{288,638,816,146},{16,638,260,146});
        for(auto size:{Canvas<>{1120,800},Canvas<>{560,830},Canvas<>{1450,730}}){
            host.setView(size,true);
            const auto panel=host.layout();
            const auto boxes=host.focus.frames(panel);
            for(int i=F::Header;i<F::Count;++i){
                const auto r=boxes[i];
                assert(r.w>0&&r.h>0);
                assert(host.focus.pick(panel,r.cx(),r.cy())==i);
            }
            assert(host.focus.pick(panel,panel.divider.cx(),panel.divider.cy())==F::None);
            assert(host.focus.pick(panel,panel.controlsToolbar.cx(),panel.controlsToolbar.cy())==F::Controls);
            assert(boxes[F::Pad].x>boxes[F::Piano].x);
            const auto t=F::Clock::now();
            assert(host.focus.hover(F::Controls,t));
            assert(!host.focus.hover(F::Controls,t+10ms));
            Probe rising,steady,pressed,retrigger,quiet;
            host.focus.draw(rising,panel,t+55ms);
            assert(rising.pixels>0&&host.focus.moving());
            host.focus.draw(steady,panel,t+150ms);
            assert(steady.maxOpacity>rising.maxOpacity&&!host.focus.moving());
            assert(steady.lastColor==theme::teal);
            host.focus.pulse(F::Controls,t+160ms);
            host.focus.draw(pressed,panel,t+160ms);
            assert(pressed.lastColor==theme::amber&&host.focus.moving());
            host.focus.pulse(F::Controls,t+350ms);
            host.focus.draw(retrigger,panel,t+350ms);
            assert(retrigger.maxOpacity==pressed.maxOpacity);
            host.focus.hover(F::None,t+370ms);
            host.focus.draw(quiet,panel,t+700ms);
            assert(!host.focus.moving()&&quiet.pixels==0);
            assert(host.focusedPointer(panel.controls.cx(),panel.controls.cy()));
            host.blur();
            assert(host.focus.hovered()==F::None&&!host.focus.moving());
        }
    }
    for(int start:{584,590,638})for(int w:{600,1120}){
        NativeWorkspace host{reference,tools,viewer,start};
        host.mapRight=true;
        host.setView({w,800},true);
        auto l=host.layout();
        const auto pad=l.regions.back().destination;
        const auto keys=l.regions[l.regions.size()-2].destination;
        assert(keys.x+keys.w==pad.x&&keys.y==pad.y);
        assert(host.point(keys.cx(),keys.cy()).first>288);
        auto [x,y]=host.point(pad.cx(),pad.cy());
        assert(x>130&&x<150&&y>710&&y<730);
        host.capture(pad.cx(),pad.cy());
        assert(host.point(keys.cx(),pad.cy(),true).first<0);
        assert(l.regions[InstrumentLayout::ViewerTools].destination.x>l.viewerToolbar.x);
    }
    {
        NativeWorkspace host{reference,tools,viewer};
        struct Pose {float yaw=2,pitch=3,zoom=1;struct {float x=4,y=5;} pan;int note=0;} pose;
        bool rack=true;
        host.setView({560,870},true);
        assert(host.orient(pose,&rack,false)&&!rack);
        rack=true;pose.pan.x=42;pose.zoom=2;pose.note=61;
        assert(!host.orient(pose,&rack,false)&&rack);
        host.setView({1120,800},false);
        assert(!host.orient(pose,&rack,false)&&pose.zoom==2);
        host.setView({1120,800},true);
        assert(host.orient(pose,&rack,false)&&rack&&pose.zoom==1&&pose.pan.x==4&&pose.note==61);
        struct Simple {float yaw=1,pitch=0,zoom=1;} simple;
        bool focus=false;
        host.setView({600,880},true);
        assert(host.orient(simple,&focus)&&focus);
        simple.yaw=3;
        host.setView({900,600},true);
        assert(host.orient(simple,&focus)&&!focus&&simple.yaw==1);
    }
    WorkspaceInteraction state;
    auto layout=[&](int w,int h){return InstrumentLayout(w,h,reference,800,tools,viewer,state.splitFor(h>w),state.heightFor(h>w));};
    auto initial=layout(1120,800);
    ControlGrid original{initial.controls,initial.controlsToolbar,90};
    assert(original.columns()==3&&original.rows()==4);
    const ControlGrid withDice{initial.controls,initial.controlsToolbar,90,90};
    assert(withDice.search().x>=initial.controlsToolbar.x+90);
    assert(withDice.search().x+withDice.search().w<withDice.clear().x);
    assert(withDice.search().w<original.search().w);
    state.scroll(original,-1);
    assert(state.firstRow==1);
    state.firstRow=original.lastRow();
    state.scroll(original,-1);
    assert(state.firstRow==original.lastRow());

    assert(state.beginResize(initial,initial.divider.cx(),initial.divider.cy()));
    assert(state.move(initial,original,480,300));
    auto wider=layout(1120,800);
    assert(ControlGrid(wider.controls,wider.controlsToolbar,90).columns()>original.columns());
    assert(state.beginResize(wider,wider.bottomDivider.cx(),wider.bottomDivider.cy()));
    assert(state.move(wider,original,560,450));
    auto shorter=layout(1120,800);
    assert(ControlGrid(shorter.controls,shorter.controlsToolbar,90).rows()<original.rows());

    for(auto size:{std::pair{560,520},std::pair{740,520},std::pair{1500,720}}){
        const auto next=layout(size.first,size.second);
        const auto stage=next.regions[InstrumentLayout::Viewer];
        assert(stage.destination.w>0&&stage.destination.h>0);
        assert(stage.destination.w==next.viewer.w-2);
        assert(stage.destination.h==next.viewer.h-2);
        assert(stage.destination.y+stage.destination.h==next.viewer.y+next.viewer.h-1);
        assert(std::abs(stage.destination.w/double(stage.destination.h)-stage.source.w/double(stage.source.h))<.02);
        assert(std::abs(stage.localX(stage.destination.cx())-viewer.cx())<=2);
        assert(std::abs(stage.localY(stage.destination.cy())-viewer.cy())<=2);
        assert(next.controls.x>=next.divider.x+next.divider.w);
        assert(next.controls.y+next.controls.h==next.bottomDivider.y);
        assert(next.controls.y==next.viewer.y&&next.controls.h==next.viewer.h);
        const auto& toolsRow=next.regions[InstrumentLayout::ViewerTools].destination;
        assert(toolsRow.y>=next.controlsToolbar.y&&toolsRow.y+toolsRow.h<=next.viewer.y);
        assert(next.controlsToolbar.y+next.controlsToolbar.h==next.controls.y);
        const ControlGrid grid{next.controls,next.controlsToolbar,90};
        const auto last=grid.cell(grid.columns()*grid.rows()-1);
        assert(last.y+last.h<=grid.panel.y+grid.panel.h);
    }

    for(auto size:{std::pair{560,650},std::pair{740,900},std::pair{900,1250}}){
        auto vertical=layout(size.first,size.second);
        assert(vertical.portrait);
        const auto scene=vertical.regions[InstrumentLayout::Viewer].destination;
        assert(scene.h==vertical.viewer.h-2&&scene.y==vertical.viewer.y+1);
        assert(vertical.viewer.x==vertical.controls.x&&vertical.viewer.w==vertical.controls.w);
        assert(vertical.viewer.y+vertical.viewer.h==vertical.divider.y);
        assert(vertical.divider.y+vertical.divider.h==vertical.controlsToolbar.y);
        assert(vertical.controlsToolbar.y+vertical.controlsToolbar.h==vertical.controls.y);
        assert(vertical.controls.y+vertical.controls.h==vertical.bottomDivider.y);
        assert(vertical.controls.y+vertical.controls.h<vertical.height);
        const auto footer=vertical.regions[InstrumentLayout::Footer];
        assert(std::abs(footer.destination.w/double(footer.destination.h)-1120./214)<.15);
        const ControlGrid grid{vertical.controls,vertical.controlsToolbar,90};
        assert(grid.cell(grid.columns()*grid.rows()-1).y+104<=vertical.controls.y+vertical.controls.h);
    }
    auto wide=InstrumentRegion::cover(viewer,{10,20,600,150});
    assert(wide.source.w==viewer.w&&wide.source.h<viewer.h);
    assert(wide.destination.w==600&&wide.destination.h==150);
    auto tall=InstrumentRegion::cover(viewer,{10,20,160,500});
    assert(tall.source.h==viewer.h&&tall.source.w<viewer.w);
    assert(std::abs(tall.localX(tall.destination.cx())-viewer.cx())<=1);
    assert(std::abs(tall.localY(tall.destination.cy())-viewer.cy())<=1);

    state.portraitHeight=.84;
    state.portraitSplit=.50;
    auto vertical=layout(650,1050);
    assert(state.beginResize(vertical,vertical.divider.cx(),vertical.divider.cy()));
    assert(state.move(vertical,{vertical.controls,vertical.controlsToolbar,90},
                      vertical.divider.cx(),vertical.divider.cy()+70));
    assert(layout(650,1050).viewer.h>vertical.viewer.h);

    for(char key:std::string("MALLET mass"))state.search.key(key);
    assert(state.search.matches("Mallet mass Play"));
    assert(!state.search.matches("Bell level Mix"));
    state.search.key(127);
    assert(state.search.empty());

    assert(!state.search.routeKey('q',false,false));
    state.search.point(true);
    assert(!state.search.routeKey('q',false,true));
    assert(!state.search.routeKey('q',true,false));
    assert(state.search.routeKey('h',false,false));
    assert(state.search.focused&&state.search.value()=="h");
    assert(state.search.point(false));
    assert(!state.search.routeKey('q',false,false));
    assert(state.search.value()=="h");
    state.search.focus();
    state.search.point(true);
    assert(!state.search.point(false));
    assert(state.search.routeKey('z',false,false));
    assert(state.search.value()=="hz");
    assert(state.search.routeKey(27,false,false)&&state.search.empty());

    NativeWorkspace native({650,66,470,444},{16,84,628,80},{16,164,628,346},638,80,true);
    Entry entry;
    native.add({10,11,14,15,"Pitch","Body",{},50,0,100,25,32,{"%"}});
    native.add({10,11,14,15,"Pitch","Mix",{},50,0,100,25,32,{"%"}});
    native.add({20,-1,-1,-1,"Level","Output",{},70,0,100,100,0,{"%"}});
    native.filter();
    assert(native.catalog.size()==2&&native.filtered.size()==2);
    for(auto size:{std::pair{560,520},std::pair{560,561},std::pair{650,1050},std::pair{1440,900}}){
        native.setView({size.first,size.second},true);
        auto l=native.layout();
        assert(l.regions[InstrumentLayout::Footer].source.y==638);
        if(l.portrait)assert(l.controlsToolbar.h==42);
        assert(l.regions[InstrumentLayout::Viewer].source.h==346);
        auto g=native.grid(l);
        assert(g.cell(g.columns()*g.rows()-1).y+104<=l.controls.y+l.controls.h);
        auto stage=l.regions[InstrumentLayout::Viewer];
        native.capture(stage.destination.cx(),stage.destination.cy());
        assert((native.point(stage.destination.cx(),stage.destination.cy(),true)==
                std::pair{stage.localX(stage.destination.cx()),stage.localY(stage.destination.cy())}));
        native.release();
    }
    native.setView({1120,800},true);
    auto l=native.layout();auto g=native.grid(l);
    int written=-1;float value=0;bool allDice=false;
    auto write=[&](int id,float v){written=id;value=v;};
    auto randomize=[&](bool all){allDice=all;};
    auto pitch=NativeWorkspace::dial(g,0,native.catalog[0]);
    assert(native.press(pitch.knob.cx(),pitch.knob.cy(),false,entry,write,randomize));
    assert(native.drag==10);
    assert(native.move(pitch.knob.cx(),pitch.knob.cy()-16,write)&&written==10&&value==60);
    native.release();
    {DialModifiers shift(true);
        assert(native.press(pitch.knob.cx(),pitch.knob.cy(),false,entry,write,randomize));
        assert(native.drag==11);
    }
    native.release();
    assert(native.press(pitch.value.cx(),pitch.value.cy(),false,entry,write,randomize));
    assert(entry.editing(10,Entry::Value));entry.cancel();
    assert(native.press(pitch.cc.cx(),pitch.cc.cy(),false,entry,write,randomize));
    assert(entry.editing(10,Entry::Controller));entry.cancel();
    assert(native.scroll(pitch.knob.cx(),pitch.knob.cy(),1,true,true,write)&&written==11&&value==33);
    assert(native.press(native.diceButton(l,true).cx(),native.diceButton(l,true).cy(),false,entry,write,randomize)&&allDice);
    native.focusedPointer(l.controls.cx(),l.controls.cy());
    assert(native.routeKey('p',true,false,false,entry));
    assert(native.routeKey('p',false,false,false,entry));
    assert(native.routeKey('i',true,false,false,entry));native.filter();
    assert(native.filtered.size()==1);
    assert(native.routeKey(27,true,false,false,entry));native.filter();
    assert(native.filtered.size()==2);
    native.blur();native.focusedPointer(5,5);
    assert(!native.routeKey('q',true,false,false,entry));
    native.focusedPointer(l.controls.cx(),l.controls.cy());
    assert(!native.routeKey('q',true,false,false,entry)); // held performance note
    assert(!native.routeKey('q',false,false,false,entry));
    native.setView({1120,800},false);
    assert((native.point(457,322)==std::pair{457,322}));

    NativeWorkspace pair({650,66,470,444},{16,84,628,80},{16,164,628,346},638,80);
    pair.setView({560,650},true);
    auto pairLayout=pair.layout();
    auto panels=pair.panelsButton(pairLayout),all=pair.allButton(pairLayout);
    assert(pair.press(panels.cx(),panels.cy(),false,entry,write,randomize)&&!pair.browsing());
    assert(pair.press(all.cx(),all.cy(),false,entry,write,randomize)&&pair.browsing());
}
