// SPDX-License-Identifier: MIT
#include <pm/dsp/capture.hpp>
#include <pm/dsp/field.hpp>
#include <pm/ui/triangles.hpp>
#include <cassert>
#include <limits>
#include <cstdio>
using namespace pm::model;

void optionsAndGestures(){
    for(auto f:{bell,wood,conga,bongo,steel,grain,ridge}){
        Options o;o.setup(f,100,true);
        for(int i:{sources,contact,matter,human,profiles,analyzer,modes,independentOut})assert(o.enabled(i));
        for(int i:{alternate,hands,polar,customIR})assert(!o.enabled(i));
        for(int i:{persist,sympathy,damper})assert(o.enabled(i)==(f!=grain&&f!=ridge));
        assert(!o.grouped()&&!o.split());
        o.set(routing,1);assert(o.grouped()&&!o.split());
        o.set(routing,2);assert(o.split());
        o.set(independentOut,0);assert(!o.grouped()&&!o.split());
        o.set(restSlot,100);
        if(applies(f,restSlot))assert(o.v[restSlot]==parts(f));
        o.set(mass,std::numeric_limits<float>::quiet_NaN());
        assert(o.v[mass]==42);
        Player a,b;
        for(int j=0;j<50;++j){
            a.time=b.time=j*4000;
            auto x=a.hit(o,j%2,48000),y=b.hit(o,j%2,48000);
            assert(x.dx==y.dx&&x.late==y.late&&x.late>=0&&x.late<=7);
        }
    }
    Options o;o.setup(conga,0);
    o.set(alternate,1);o.set(hands,1);o.set(human,0);
    Player p;
    auto first=p.hit(o,0,48000);p.time+=2400;
    auto next=p.hit(o,0,48000);assert(first.power>next.power);
    Response m;m.latch(o,0,48000,first);double k=m.keep(1);
    o.set(pressure,100);m.update(o,0,48000);assert(m.keep(1)<k);
    o.set(damper,0);m.update(o,0,48000);assert(m.keep(1)==k);
    o.set(tension,130);m.latch(o,0,48000,first);assert(m.pitch>1);
    o.set(matter,0);o.set(contact,0);o.set(persist,0);
    m.latch(o,0,48000,first);assert(m.restart&&m.drive==1&&m.bounce==0&&m.pitch==1&&m.keep(3)==1);
}

void impulse(){
    Options o;o.setup(bell,0);o.set(customIR,1);
    ImportedIR ir;
    constexpr char name[]="build/test-impulse.wav";
    auto* file=std::fopen(name,"wb");assert(file);
    const unsigned char data[]={
        'R','I','F','F',44,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,
        1,0,2,0,128,187,0,0,0,238,2,0,4,0,16,0,'d','a','t','a',8,0,0,0,
        0,64,0,0,0,0,0,64};
    assert(std::fwrite(data,1,sizeof data,file)==sizeof data);
    std::fclose(file);
    assert(ir.load(name,48000));std::remove(name);
    ir.begin(o,48000,false);assert(o.v[irReady]);
    for(int i=0;i<2048;i++){
        double l=0,r=0;ir.add(i==0,l,r);
        assert(i==512?l>.1:std::abs(l)<1.e-5);
        assert(i==513?r>.1:std::abs(r)<1.e-5);
    }
    ir.begin(o,96000,false);assert(!o.v[irReady]);
    assert(!ir.load(name,48000));
    ir.begin(o,48000,false);assert(!o.v[irReady]);
}

int main(){
    optionsAndGestures();impulse();
    Spectrum s;Options o;o.setup(steel,0);
    for(int j=0;j<2048;j++)s.push(sin(2*std::numbers::pi*1000*j/48000),48000,o);
    assert(std::abs(o.v[peakHz]-1000)<12);
    pm::ui::Hit h{0,1,0,0};
    pm::ui::Vertex a{0,0,0,0x30ffffff},b{0,1,0,0x30ffffff},c{1,0,0,0x30ffffff};
    assert(!pm::ui::hitTriangle(a,b,c,.3,.3,0,h));
}

