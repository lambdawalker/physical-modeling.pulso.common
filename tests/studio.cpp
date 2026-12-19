// SPDX-License-Identifier: MIT
#include <pm/ui/studio.hpp>
#include <cassert>
#include <limits>

using namespace pm::dsp::studio;

static double energy(int model,int hz,int sr){
    Rack<1> r;
    r.set(microphone,model);r.prepareAll(sr);
    double sum=0;
    for(int i=0;i<sr/10;i++){
        double x=.1*std::sin(6.283185307*hz*i/sr);
        double y=r.process(0,x);
        if(model==0)assert(x==y);
        if(i>sr/20)sum+=y*y;
    }
    return sum;
}
static void checkModels(int sr){
    double ratio[4]{};
    for(int m=0;m<4;m++)ratio[m]=energy(m,8000,sr)/energy(m,200,sr);
    assert(ratio[2]>ratio[1]*2&&ratio[1]>ratio[3]*2);
    Rack<2> r;
    r.prepareAll(sr);
    assert(r.process(0,.4)==.4);
    r.set(microphone,3);r.prepareAll(sr);
    assert(std::abs(r.process(0,.4)-.4)<.01);
    assert(r.process(1,0)==0);
    r.set(microphone,0);r.set(highpass,200);r.set(compression,55);r.set(tone,4);
    r.prepareAll(sr);
    for(int i=0;i<sr/4;i++)r.process(0,.4);
    assert(std::abs(r.process(0,.4))<1.e-6);
    r.set(bypass,1);r.prepareAll(sr);
    for(int i=0;i<sr/4;i++)r.process(0,.4);
    assert(std::abs(r.process(0,.4)-.4)<1.e-6);
    r.set(angle,85);r.set(distance,120);r.clear();r.prepareAll(sr);
    assert(r.process(0,.4)<.22);
}
static void checkReturns(int sr){
    Settings fx;
    Returns r;
    fx.set(timeMs,100);fx.set(echo,100);fx.set(feedback,45);
    r.setup(sr,fx);
    double l=0,rgt=0;
    for(int i=0;i<sr/4;i++){
        l=rgt=0;r.add(i==0,l,rgt);
        if(i<sr/10)assert(std::abs(l)+std::abs(rgt)<1.e-8);
        if(i==sr/10)assert(l>.67&&std::abs(rgt)<1.e-7);
        if(i==sr/10+sr/100)assert(rgt>.67);
        if(i==sr/5)assert(l>0&&l<.68);
    }
    r.clear();
    for(int i=0;i<sr/4;i++){
        l=rgt=0;r.add(0,l,rgt);assert(l==0&&rgt==0);
    }
    fx.set(echo,0);fx.set(reverb,70);r.clear();r.setup(sr,fx);
    double early=0,late=0,diff=0;
    for(int i=0;i<sr;i++){
        l=rgt=0;r.add(i==0,l,rgt);
        if(i<sr/50)assert(l==0&&rgt==0);
        if(i<sr/2)early+=l*l+rgt*rgt;
        else late+=l*l+rgt*rgt;
        diff+=std::abs(l-rgt);
    }
    assert(early>late&&late>0&&diff>0);
    fx.set(bypass,1);r.clear();r.setup(sr,fx);
    for(int i=0;i<sr/4;i++){
        l=.1;rgt=.2;r.add(1,l,rgt);assert(l==.1&&rgt==.2);
    }
}
static void checkInput(){
    struct Pose {
        struct {float x=0,y=0;}pan;
        float yaw=0,pitch=0,zoom=1;
        void resetView(){*this={};}
    } p;
    pm::ui::StudioPanel panel{400,{28,140,600,250},true,.6f,1.8f};
    int writes=0;
    auto write=[&](int i,float v){++writes;panel.values.set(i-400,v);};
    auto press=[&](int x,int y,bool middle=false,bool shift=false,bool ctrl=false){
        return panel.mouse(panel.pair(),true,true,x,y,true,middle,shift,ctrl,write);
    };
    auto release=[&](bool middle=false){
        assert(panel.mouse(panel.pair(),true,true,10,20,false,middle,false,false,write));
    };
    assert(press(200,220,true));
    assert(panel.move(p,230,235,write)&&p.yaw>0&&p.pitch>0);
    release(true);
    assert(press(200,220,true,true));
    assert(panel.move(p,234,214,write)&&p.pan.x==34&&p.pan.y==6);
    release(true);
    assert(press(200,220,true,false,true));
    assert(panel.move(p,200,80,write)&&p.zoom==1.8f);
    panel.blur();assert(!panel.move(p,240,210,write));
    assert(panel.key(p,true,true,0,write)&&p.pan.x==0&&p.zoom==1&&p.yaw==0);
    assert(writes==0&&!press(200,220));
    assert(press(45,160)&&panel.open);release();
    auto c=panel.choice(3,0);
    assert(press(c.cx(),c.cy())&&panel.values.get(microphone)==3);release();
    auto d=panel.dial(5);
    assert(press(d.knob.cx(),d.knob.cy()));
    assert(panel.move(p,400,d.knob.cy()-80,write));release();
    assert(panel.values.get(reverb)==50);
    assert(press(d.value.cx(),d.value.cy()));release();
    for(unsigned key:{'2','3','\r'})assert(panel.key(p,true,false,key,write));
    assert(panel.values.get(reverb)==23);
    assert(press(955,95)&&panel.values.get(bypass)==1);release();
    assert(panel.key(p,true,false,27,write)&&!panel.open);
}
int main(){
    Settings f;
    f.set(feedback,1000);assert(f.get(feedback)==82);
    f.set(tone,std::numeric_limits<float>::quiet_NaN());assert(f.get(tone)==0);
    for(int sr:{44100,48000,96000,192000}){checkModels(sr);checkReturns(sr);}
    checkInput();
}
