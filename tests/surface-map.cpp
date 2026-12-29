// SPDX-License-Identifier: MIT
#include <pm/ui/surface_map.hpp>
#include <pm/ui/surface_pad.hpp>
#include <pm/ui/triangles.hpp>
#include <cassert>
using namespace pm;
int main(){
    auto red=ui::blendPattern(0,0xffff0000u);assert(red==0x30300000u);
    auto overlap=ui::blendPattern(red,0xff00ff00u);assert(overlap==0x57273000u);
    assert(ui::blendPattern(0xffff0000u,0xff0000ffu)==0xffcf0030u);
    assert((overlap>>24)<255); // Crossing transparent lobes must not become opaque.
    assert(ui::compositeRGB(0,0x646464)==0x646464);
    assert(ui::compositeRGB(0xff102030,0xffffff)==0x102030);
    assert(ui::compositeRGB(red,0x646464)==0x815151);
    using enum execution::SurfaceShape;
    execution::Surface shapes[]={{rectangle},{disk},{annulus,1,1,.82,1.5707963267948966,1,-1},{trapezoid,.3,.95,.8,0,1,1,{{1,.3},{.8,.45},{.1,1},{0,.95}}},{superellipse,1,1,.8,0,1,1,{},2/.17}};
    for(auto shape:shapes)for(bool physical:{false,true}){
        ui::SurfaceMap map{shape,physical};
        for(int i=1;i<20;i++)for(int j=1;j<20;j++){
            double x=i/20.,y=j/20.;auto p=map.forward(x,y);
            if(!map.contains(p.x,p.y))continue;
            auto back=map.inverse(p.x,p.y);assert(std::abs(back.x-x)<1e-10&&std::abs(back.y-y)<1e-10);
        }
        auto clipped=map.inverse(-1,2);auto shown=map.forward(clipped.x,clipped.y);
        assert(shown.x>=-1e-12&&shown.x<=1+1e-12&&shown.y>=-1e-12&&shown.y<=1+1e-12);
    }
    ui::SurfaceMap rim{shapes[2]};assert(!rim.contains(.5,.5));assert(rim.contains(.5,.99));
    auto bottom=rim.forward(0,0),top=rim.forward(0,1);assert(bottom.y>top.y); // physical rim radial direction
    ui::SurfaceMap bell{shapes[3]};assert(std::abs(bell.forward(0,.8).x-.275)<1e-12);assert(std::abs(bell.inverse(.275,.8).x)<1e-12);
    auto raw=ui::SurfaceMap{shapes[3],false}.forward(.1,.8);assert(raw.x==.1&&raw.y==.8);
    ui::SurfacePad pad;pad.box={0,0,310,310};ui::SurfacePad::State state;state.geometry=shapes[2];state.count=3;
    assert(!pad.target(pad.plot().cx(),pad.plot().cy(),state));
    assert(!pad.target(0,0,state));
    auto edge=pad.target(pad.plot().cx(),pad.plot().y+3,state);
    assert(edge&&edge->x>.99&&edge->y>.1&&edge->y<.2);
    for(int i=0;i<4;++i)assert(*pad.tooltip(pad.tool(i).cx(),pad.tool(i).cy()));
    assert(!*pad.tooltip(pad.plot().cx(),pad.plot().cy()));
    assert(*pad.tooltip(pad.hitButton().cx(),pad.hitButton().cy()));
    pad.settings=true;
    assert(*pad.tooltip(pad.closeBox().cx(),pad.closeBox().cy()));
    pad.settings=false;
    int calls=0;ui::SurfacePad::Event last{};double a=0,b=0;
    auto write=[&](ui::SurfacePad::Event event,double x,double y){calls++;last=event;a=x;b=y;};
    // Dock, execution editor and expanded surface share all hit boxes.
    for(auto box:{ui::Rect{22,644,248,134},ui::Rect{40,235,310,310},ui::Rect{40,170,580,339}}){
        ui::SurfacePad test{box};
        test.settings=true;
        auto r=test.popup(),close=test.closeBox();
        assert(r.x>=box.x+34&&r.x+r.w<=box.x+box.w-34&&r.y+r.h<=box.y+box.h);
        assert(close.x+close.w<=r.x+r.w-6&&close.y>=r.y+6);
        for(int i=0;i<3;++i){
            auto label=test.dialLabel(i);
            auto control=test.dial(i);
            assert(label.y>=close.y+close.h+8&&label.y+label.h<=control.knob.y);
            assert(control.knob.y+control.knob.h<control.value.y);
            assert(control.value.y+control.value.h<=r.y+r.h-8);
            assert(label.x>=r.x+8&&label.x+label.w<=r.x+r.w-8);
        }
        assert(test.down(close.cx(),close.cy(),false,state,write));
        assert(!test.settings&&test.drag==-1&&calls==0);
    }
    auto plot=pad.plot();pad.down(plot.cx(),plot.cy(),false,state,write);assert(calls==0); // annulus hole is not a hit
    auto target=ui::SurfaceMap{state.geometry}.forward(.25,.5);
    pad.down(plot.x+int(target.x*(plot.w-1)),plot.y+int((1-target.y)*(plot.h-1)),false,state,write);assert(last==ui::SurfacePad::Position&&std::abs(a-31.75)<1&&std::abs(b-63.5)<5);pad.up();
    int before=calls;pad.down(pad.tool(3).cx(),pad.tool(3).cy(),false,state,write);assert(!pad.physical&&calls==before);
    pad.down(pad.face(2).cx(),pad.face(2).cy(),false,state,write);assert(last==ui::SurfacePad::Face&&a==2);
    pad.down(pad.hitButton().cx(),pad.hitButton().cy(),false,state,write);assert(last==ui::SurfacePad::Audition);
    pad.down(pad.tool(2).cx(),pad.tool(2).cy(),false,state,write);assert(pad.settings);auto d=pad.dial(2);
    pad.down(d.knob.cx(),d.knob.cy(),false,state,write);pad.move(d.knob.cx(),d.knob.cy()-16,state,write);assert(last==ui::SurfacePad::Rotation&&a>0);pad.up();
}
