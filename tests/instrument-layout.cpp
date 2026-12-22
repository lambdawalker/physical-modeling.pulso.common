// SPDX-License-Identifier: MIT
#include "pm/ui/instrument_layout.hpp"
#include <cassert>

int main(){
    using namespace pm::ui;
    const Rect reference{650,66,470,520};
    WorkspaceInteraction state;
    auto layout=[&](int w,int h){return InstrumentLayout(w,h,reference,800,state.split,state.height);};
    auto initial=layout(1120,800);
    ControlGrid original{initial.controls,90};
    assert(original.columns()==3&&original.rows()==4);
    state.scroll(original,-1);
    assert(state.firstRow==1);
    state.firstRow=original.lastRow();
    state.scroll(original,-1);
    assert(state.firstRow==original.lastRow());

    assert(state.beginResize(initial,initial.divider.cx(),initial.divider.cy()));
    assert(state.move(initial,original,480,300));
    auto wider=layout(1120,800);
    assert(ControlGrid(wider.controls,90).columns()>original.columns());
    assert(state.beginResize(wider,wider.bottomDivider.cx(),wider.bottomDivider.cy()));
    assert(state.move(wider,original,560,450));
    auto shorter=layout(1120,800);
    assert(ControlGrid(shorter.controls,90).rows()<original.rows());

    for(auto size:{std::pair{740,520},std::pair{850,900},std::pair{1500,720}}){
        const auto next=layout(size.first,size.second);
        const auto stage=next.regions[1];
        assert(stage.destination.w>0&&stage.destination.h>0);
        assert(std::abs(stage.destination.w/double(stage.destination.h)-650./520)<.02);
        assert(stage.localX(stage.destination.cx())>=stage.source.cx()-2);
        assert(stage.localY(stage.destination.cy())>=stage.source.cy()-2);
        assert(next.controls.x>=next.divider.x+next.divider.w);
        assert(next.controls.y+next.controls.h==next.bottomDivider.y);
        const ControlGrid grid{next.controls,90};
        const auto last=grid.cell(grid.columns()*grid.rows()-1);
        assert(last.y+last.h<=grid.panel.y+grid.panel.h);
    }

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
