// SPDX-License-Identifier: MIT
#include <pm/ui/studio.hpp>
#include <cassert>
#include <pm/dsp/radiation.hpp>
#include <limits>
#include <map>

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
static void checkPaths(int sr){
    namespace ac=pm::acoustic;
    assert(ac::polar(ac::cardioid,-1)==0&&ac::polar(ac::omni,-1)==1);
    assert(ac::polar(ac::figure8,-1)==-1&&ac::polar(ac::figure8,0)==0);
    assert(ac::polar(ac::supercardioid,-1)<0);
    ac::Vec half{8,10,4};
    auto bend=ac::bell(half,3,0,.45);
    assert((bend.contact.position-ac::bell(half,2,1,.45).contact.position).length()<1.e-6);
    bend=ac::bell(half,3,1,.45);
    assert((bend.contact.position-ac::bell(half,1,0,.45).contact.position).length()<1.e-6);
    Rack<1> r;
    auto s=r.slot[0];
    s[polarA]=ac::cardioid;
    r.set(distance,34.3f);
    r.prepareAll(sr);
    auto site=ac::Source{{0,0,4},{0,0,1}};
    r.emit(0,{half,site,site});
    assert(std::abs(r.field.input[0].target[0].delay-sr*.001)<.001);
    int first=-1;
    for(int i=0;i<sr/100;++i)if(std::abs(r.process(0,i==0))>1.e-5&&first<0)first=i;
    assert(std::abs(first-.001*sr)<1.01);
    s[backA]=1;r.clear();r.prepareAll(sr);r.emit(0,{half,site,site});
    for(int i=0;i<sr/100;++i)assert(std::abs(r.process(0,i==0))<1.e-9);
    s[backA]=0;s[polarB]=ac::cardioid;s[azB]=s[elB]=s[levelB]=s[modelB]=0;
    s[cmB]=r.get(distance);s[invertB]=1;
    r.clear();r.prepareAll(sr);r.emit(0,{half,site,site});
    for(int i=0;i<sr/100;++i)assert(std::abs(r.process(0,i==0))<1.e-8);
    s[cmB]=75;s[alignTime]=1;
    r.clear();r.prepareAll(sr);r.emit(0,{half,site,site});
    r.process(0,.5);
    assert(r.field.input[0].ray[0].delay==r.other.input[0].ray[0].delay);
    r.clear();r.prepareAll(sr);r.emit(0,{half,site,site});
    for(int i=0;i<sr/100;++i)assert(r.process(0,0)==0);
}
static void checkRoom(){
    Rack<1> r;
    r.bpm=100;r.global[syncNote]=3;r.set(echo,100);r.prepareAll(48000);
    for(int i=0;i<=14400;i++){
        double l=0,h=0;r.wet.add(i==0,l,h);
        if(i<14400)assert(l==0);
        else assert(l>.67);
    }
    r.set(echo,0);r.global[early]=60;r.global[impulse]=80;
    int previous=0;
    for(int j=0;j<4;j++){
        r.global[space]=float(j);r.clear();r.prepareAll(48000);
        double energy=0;int first=0;
        for(int i=0;i<16500;i++){
            double l=0,h=0;r.wet.add(i==0,l,h);
            if(l!=0&&first==0)first=i;
            energy+=(l-h)*(l-h);
        }
        assert(first>previous&&energy>.001);previous=first;
        r.wet.clear();
        for(int i=0;i<16500;i++){double l=0,h=0;r.wet.add(0,l,h);assert(l==0&&h==0);}
    }
    r.global[ceiling]=-6;r.global[drive]=18;r.global[bandGain]=12;
    r.global[quality]=6;r.global[match]=1;r.prepareAll(48000);
    double l=1,h=-.5;r.limit(l,h);assert(l<.502&&l>0&&h==-.5*l);
    for(int i=0;i<48000;i++){
        if(!(i%256)){r.global[frequency]=i%512?60:14000;r.prepareAll(48000);}
        double y=r.process(0,std::sin(.17*i));
        assert(std::isfinite(y)&&std::abs(y)<10);
    }
}
static void checkStudioEditor(){
    using P=pm::ui::StudioPanel;
    P p{600,{14,125,600,370},true,.4f,2.f};
    p.open=true;
    auto click=[&](pm::ui::Rect area){
        for(bool down:{true,false})
            assert(p.mouse(p.pair(),true,true,area.cx(),area.cy(),down,false,false,false,
                           [&](int id,float v){p.values.set(id-600,v);}));
    };
    click(P::tab(P::mics));click(P::cell(5,2,228));
    click(P::cell(3,1,155));click(P::cell(5,4,228));
    assert(p.values.slot[0][polarA]==2&&p.values.slot[0][polarB]==4);
    click(P::tab(P::compare));click(P::cell(3,1,190,33));
    p.values.slot[0][polarB]=0;p.values.set(echo,80);
    click(P::cell(3,0,190,33));
    assert(p.values.slot[0][polarB]==4&&p.values.get(echo)==0);
    click(P::cell(3,1,190,33));
    assert(!p.values.slot[0][polarB]&&p.values.get(echo)==80);
    auto bank=p.capture(p.pair());p.values.slot[0][polarB]=2;p.values.set(echo,0);
    p.apply(p.pair(),bank,pm::ui::RecordingPreset::room,[&](int id,float v){p.values.set(id-600,v);});
    assert(p.values.slot[0][polarB]==2&&p.values.get(echo)==80);
}
static void checkSharedModelPresentation(){
    namespace md=pm::model;
    pm::ui::StudioPanel panel{600,{14,125,600,370},false,.4f,2.f,md::bell,1800};
    panel.options.instrumentOwned=true;
    for(int mode=1;mode<=16;mode++){
        panel.options.set(md::mode,float(mode));
        for(int row=0;row<=18;row++)for(int col=0;col<=64;col++){
            auto p=panel.modePoint(row/18.,col/64.);
            for(double v:p)assert(std::isfinite(v));
            double a=row/18.,b=col/64.;int k=mode-1;
            assert(std::abs(p[0]-(b*2-1)*(.62+.38*a))<1e-12);
            assert(std::abs(p[2]-std::cos((k%5+1)*3.14159*b)*std::cos((k/5+1)*3.14159*a))<1e-12);
        }
    }
    const pm::ui::MicStrip mic{2,32,33,34,0,30,0};
    std::map<int,float> writes;
    panel.recordingPreset(mic,2,[&](int id,float value){writes[id]=value;});
    assert(writes[33]==38&&writes[34]==18&&writes[panel.local(mic,polarB)]==2);
    assert(writes[panel.local(mic,cmB)]==104&&writes[panel.local(mic,azB)]==54);
    for(auto [id,v]:writes){(void)v;assert(id<1800);}
    writes.clear();panel.recordingPreset(mic,-1,[&](int id,float v){writes[id]=v;});assert(writes.empty());
}
static void checkPhysicalMicProjection(){
    namespace ac=pm::acoustic;namespace md=pm::model;
    pm::ui::StudioPanel panel{600,{14,125,600,370},false,.4f,2.f,md::bell,1800};
    panel.options.instrumentOwned=true;
    struct Rig {struct Vec{float x=0,y=0,z=0;};struct Pickup{Vec position,axis,across;int pattern=0,model=0;bool active=false;}pickup[2];} rig;
    const ac::Vec half{18,8,6};auto& s=panel.values.slot[0];
    panel.options.set(md::sources,0);s[polarA]=s[polarB]=0;
    panel.placePhysical(rig,0,21,24,1,half,10);
    assert(!rig.pickup[0].active&&!rig.pickup[1].active);
    s[polarB]=ac::cardioid;panel.placePhysical(rig,0,21,24,1,half,10);
    assert(!rig.pickup[0].active&&rig.pickup[1].active); // B alone leaves Classic A intact.
    panel.options.set(md::sources,1);s[polarB]=0;
    panel.placePhysical(rig,0,21,24,1,half,10);
    assert(rig.pickup[0].active&&rig.pickup[0].pattern==ac::omni&&!rig.pickup[1].active);
    for(double units:{1./9.5,1.,10.})for(float distance:{3.f,24.f,150.f})
    for(float azimuth:{-150.f,0.f,75.f})for(float elevation:{-70.f,0.f,65.f}){
        s[polarA]=s[polarB]=ac::cardioid;s[azA]=s[azB]=azimuth;s[elA]=s[elB]=elevation;
        s[cmB]=distance;s[angleB]=21;s[backB]=1;
        const auto before=panel.values;
        panel.placePhysical(rig,0,21,distance,1,half,units);
        for(int j=0;j<2;++j){
            ac::Capsule capsule(panel.values.place(0,j!=0),21);
            const auto expected=capsule.radial*(capsule.surface(half)+distance);
            const auto actual=rig.pickup[j].position;
            assert(std::abs(actual.x/units-expected.x)<3e-5&&std::abs(actual.y/units-expected.y)<3e-5&&std::abs(actual.z/units-expected.z)<3e-5);
            const auto axis=rig.pickup[j].axis;
            assert(std::abs(axis.x-capsule.back.x)<1e-6&&std::abs(axis.y-capsule.back.y)<1e-6&&std::abs(axis.z-capsule.back.z)<1e-6);
        }
        assert(std::equal(&before.slot[0][0],&before.slot[0][0]+localCount,&panel.values.slot[0][0]));
    }
}
int main(){
    checkRoom();checkStudioEditor();checkSharedModelPresentation();checkPhysicalMicProjection();
    Settings f;
    f.set(feedback,1000);assert(f.get(feedback)==82);
    f.set(tone,std::numeric_limits<float>::quiet_NaN());assert(f.get(tone)==0);
    for(int sr:{44100,48000,96000,192000}){checkPaths(sr);checkModels(sr);checkReturns(sr);}
    checkInput();
}
