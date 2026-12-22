// SPDX-License-Identifier: MIT
#include "pm/ui/instrument_layout.hpp"
#include <cassert>

int main(){
    using namespace pm::ui;
    const Rect reference{650,66,470,520};
    constexpr Rect tools{16,84,628,42}, viewer{28,135,604,376};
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
}
