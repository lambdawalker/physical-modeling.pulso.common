// SPDX-License-Identifier: MIT
#include <pm/audio/event_queue.hpp>
#include <pm/engines/strike/surface.hpp>
#include <pm/engines/strike/excitation.hpp>
#include <cassert>
#include <pm/dsp/performance.hpp>
#include <pm/ui/hand_surface.hpp>
#include <pm/ui/strike_pad.hpp>
#include <pm/ui/key_editor.hpp>
#include <pm/ui/point_pad.hpp>
#include <pm/engines/strike/aim.hpp>
#include <pm/engines/strike/hand.hpp>
#include <pm/engines/strike/gestures.hpp>

namespace strike = pm::engines::strike;

// A motion engine can send continuous control data without a note or XY grid.
static void queue() {
    struct Motion { float speed, pressure; };
    pm::audio::EventQueue<Motion, 4> q;
    int count = 0;
    q.push({-1.f, .5f});
    q.drain([&](Motion m) {
        assert(m.speed == -1 && m.pressure == .5f);
        ++count;
        assert(q.push({2.f, 1.f}));
    });
    assert(count == 1);
    q.drain([&](Motion m) { assert(m.speed == 2); ++count; });
    assert(count == 2);
    for (int pass = 0; pass < 100; ++pass) {
        for (int i = 0; i < 4; ++i) assert(q.push({float(i), .5f}));
        assert(!q.push({4, 1}));
        int next = 0;
        q.drain([&](Motion m) { assert(m.speed == next++); });
        assert(next == 4);
    }
}

static void encoding() {
    enum class Area { none, skin, rim };
    using Point = strike::Point<Area, 2>;
    using Tap = strike::Strike<Point>;
    static_assert(Point{}.pack() == 0);
    static_assert(Point::unpack(Point::maxCode + 1) == Point{});
    static_assert(Point{Area::skin, 128, 5}.pack() == 0);
    static_assert(Tap{-1, 10, {}}.pack() == 0);
    for (unsigned code = 0; code <= Point::maxCode; ++code) {
        Tap tap{127, 126, Point::unpack(code)};
        assert(tap.point.pack() == code);
        auto copy = Tap::unpack(tap.pack());
        assert(copy.action == 127 && copy.velocity == 126 && copy.point == tap.point);
    }
}

static void impulses() {
    assert(strike::edgeOverlap(-1, 1) == 1 && strike::edgeOverlap(1, 1) == 0);
    assert(strike::edgeOverlap(1, 2) == .5 && strike::edgeOverlap(1, 0) == 0);
    assert(strike::Projection(0.)(2., 3.) == 2.);
    assert(std::abs(strike::Projection(std::numbers::pi / 2)(2., 3.) - 3.) < 1e-12);
    double a[] = {1., -1., 0.}, b[] = {.5, 0., 1.};
    auto lateral = [](unsigned mode) { return mode == 1 ? -.5 : .25; };
    for (double samples : {.3, 1., 2.75, 7., 27.}) {
        double ring[7][3]{};
        strike::addPulse(ring, 6, a, samples, 2., .8, lateral);
        strike::addPulse(ring, 0, b, 1.25, 3., .1, lateral);
        strike::addPulse(ring, 1, a, 0., 1., 0., lateral);
        for (unsigned j = 0; j < 3; ++j) {
            double sum = 0;
            for (auto& frame : ring) sum += frame[j];
            assert(std::abs(sum - (2. * a[j] + 3. * b[j])) < 1e-12);
        }
        if (samples <= 1.) assert(ring[6][0] == 2. && ring[6][1] == -2.);
        if (samples == 2.75) assert(ring[6][0] > -ring[6][1] && ring[1][1] < 0.);
    }
}
static void hands() {
    using namespace strike::hand;
    Aim a;
    a.position(0,127);
    a.position(1,127);
    assert(std::abs(Disk(a.point).radius()-1)<1e-10);
    a.position(0,64);a.position(1,64);
    assert(Disk(a.point).radius()==0);
    Fingers pads(a,.5);
    assert(std::abs(pads.project([](double r,double phi){return r*std::sin(phi);}))<1e-12);
    Touch tap{a,6,12,120},decoded;
    char message[64];tap.encode(message);
    assert(decoded.decode(message,7,15)&&decoded.aim.point==a.point&&decoded.velocity==120);
    assert(!decoded.decode(message,6,15)&&!decoded.decode("1,2,3,4,5,6junk",7,15));
    pm::ui::HandTake take;
    take.begin(120);take.add(tap,24);
    assert(take.events.size()==7&&take.events[0].number==104&&take.events[5].channel==6);
    assert(take.events[5].number==24&&take.events[5].value==120);
    take.begin(120);take.add(tap,36,false);
    assert(take.events.size()==5&&take.events[3].number==36);
    strike::StickInput input;
    assert(input.control(2,104,43)&&input.channels[2].point.face==rim);
    assert(input.control(2,104,85)&&input.channels[2].point.face==shell);
    assert(input.control(2,102,19)&&input.channels[2].point.x==19&&!input.channels[3].point.face);
    assert(!input.control(2,20,19)&&!input.channels[2].point.face);
    assert(input.submit("surfaceStrike",message,7,15));
    assert(!decoded.decode("0,64,0,1,1,100",7,15));
    assert(std::abs(wallMode({shell,0,30},1)-wallMode({shell,127,30},1))<1e-12);
}
static void gestures(){
    namespace g=strike::gesture;
    for(int i=0;i<=g::thumb;i++){
        unsigned code=g::feedback(15,true,252,i,123);
        assert(g::actionOf(int(float(code)))==i&&((code>>11)&255)==252);
    }
    using Bank=g::Bank<200,2>;
    float a[Bank::total]{};
    assert(Bank::selected(a,0,12)==12);
    for(int cc=0;cc<128;cc++){
        int v=Bank::fromCC(cc);
        assert(v>=1&&v<=7);
        a[Bank::id(0)]=float(v);
        assert(Bank::selected(a,0,12)==g::flat+v-1);
        assert(Bank::selected(a,2,12)==12);
    }
    assert(Bank::step(1,-1)==7&&Bank::step(7,1)==1);
    for(int s=0;s<32;s++){
        Bank::mark(a,1,s,g::slap,[&](int i,int v){a[i]=float(v);});
        assert(Bank::decode(a,1,s,g::slap-g::flat)==g::slap);
        assert(Bank::decode(a,0,s,4)==4&&Bank::decode(a,2,s,4)==4);
    }
    assert(a[Bank::mask(1,31)]==65535);
    Bank::mark(a,1,31,4,[&](int i,int v){a[i]=float(v);});
    assert(Bank::decode(a,1,31,4)==4&&Bank::decode(a,1,15,4)==g::slap);
    struct Shape {double r,hold,tone,bright,noise;};
    auto c=g::contact(Shape{.4,.72,1,1,.4},Shape{.98,.12,.1,2,.6},.6,true);
    assert(c.r==.6&&c.hold==0&&c.tone==.1&&c.bright==2&&c.noise==.5);
}
static void performance(){
    using Bank=pm::dsp::DepthBank<10,2,3,7>;
    static_assert(Bank::id(7,1)==13&&Bank::source(12)==3&&Bank::part(13)==1);
    pm::dsp::LiveDepths<Bank> depths;
    depths.set(13,29);
    depths.set(Bank::map(13),27);
    assert(depths.control(26,127)&&depths.active[13]==100&&depths.active[11]==0);
    depths.set(13,29);
    assert(depths.active[13]==100&&depths.patch[13]==29);
    assert(!depths.control(121,0)&&depths.active[13]==29);
    pm::dsp::Performance a,b;
    a.seed(15,1);b.seed(15,1);
    for(int j=0;j<100;++j){
        assert(a.apply(17,0,20,0)==17);
        b.draw();
        auto n=a.midi(127,30);
        assert(n==b.midi(127,30)&&n>=89&&n<=127);
    }
}
static void pointShapes(){
    pm::dsp::Performance random;
    for(int shape=0;shape<2;++shape){
        bool corner=false,right=false,up=false;
        for(int n=0;n<20000;++n){
            int cx=n%2?64:0,cy=n%2?64:127;
            int x=cx,y=cy;
            random.point(x,y,25,35,shape);
            assert(x>=0&&x<=127&&y>=0&&y<=127);
            double dx=(x-cx)/31.75,dy=(y-cy)/44.45;
            assert(std::abs(dx)<=1&&std::abs(dy)<=1);
            if(shape==0)assert(dx*dx+dy*dy<=1);
            corner|=dx*dx+dy*dy>1;
            right|=dx>.9;up|=dy>.9;
        }
        assert(corner==(shape==1)&&right&&up);
        int x=64,y=64;
        random.point(x,y,0,0,shape);assert(x==64&&y==64);
        random.point(x,y,0,35,shape);assert(x==64);
    }
    pm::ui::PointPad pad;
    pm::ui::Entry entry;
    pm::ui::PointPad::Data data{0,4,0,{0,1,64,25,102,-1},{2,3,64,35,103,-1}};
    float p[5]{};
    auto write=[&](int id,float value){p[id]=value;};
    auto click=[&](pm::ui::Rect r){assert(pad.down(r.cx(),r.cy(),false,data,entry,write));};
    for(bool compactPanel:{false,true})for(bool expanded:{false,true}){
        pad.shortView=compactPanel;pad.open=expanded;
        auto area=pad.area(expanded),plot=pad.plotArea(expanded);
        assert(area.w==area.h&&plot.w==plot.h);
        if(expanded){
            assert(area.cx()==pad.panel().cx());
            assert(area.y+area.h<=pad.panel().y+pad.panel().h);
        }else{
            assert(area.x+area.w<=pad.shape(0,false).x&&area.x+area.w<=pad.expand.x);
            assert(area.y+area.h<=pad.number(0).y);
        }
        click(area);
        assert(pad.drag==0&&p[0]==64&&p[2]==64);
        for(int dx:{0,plot.w/2,plot.w-1}){
            pad.move(plot.x+dx,plot.y+plot.h-1-dx,data,write);
            assert(p[0]==p[2]&&p[0]==(dx==0?0:dx==plot.w-1?127:64));
        }
        pad.move(plot.x,plot.y,data,write);assert(p[0]==0&&p[2]==127);
        pad.move(plot.x+plot.w-1,plot.y+plot.h-1,data,write);assert(p[0]==127&&p[2]==0);
    }
    pad={};
    click(pad.expand);assert(pad.open);
    click(pad.shape(1,true));assert(p[4]==1);
    click(pad.slider(1));assert(std::abs(p[3]-50)<2&&p[1]==0);
    click(pad.area(true));assert(p[0]==64&&p[2]==64);
    pad.move(2000,-5,data,write);assert(p[0]==127&&p[2]==127);
    click(pad.amount(0));assert(entry.editing(1,pm::ui::Entry::Value));
    click(pad.badge(1));assert(entry.editing(3,pm::ui::Entry::Controller));
    click(pad.close);assert(!pad.open);
}
static void executionProfiles(){
    namespace ep=pm::play;
    std::array<float,ep::Book::size(ep::Dueto)> data{};
    ep::Book book{ep::Cuero,0,3,data.data()};
    ep::Controls cc;pm::dsp::Performance rng;
    ep::Route r{0,0};
    for(int mode=0;mode<3;mode++){
        data[1]=mode;
        cc.receive(mode,2,102,mode==1?51:13);
        cc.receive(mode,2,112,mode==2?26:127);
        assert(cc.delta(2,0)==-13&&cc.delta(3,0)==0);
        cc.receive(mode,2,121,0);assert(cc.delta(2,0)==0);
    }
    for(auto kind:{ep::Cuero,ep::Dueto,ep::Foundry,ep::Madera,ep::Chispa,ep::Semilla,ep::Surco}){
        book.kind=kind;
        for(int layout=1;layout<=4;layout++){
            data[0]=layout;
            for(int n=0;n<128;n++){
                auto route=book.route(n);
                if(!route.assigned())continue;
                auto p=book.read(route);
                assert(p[ep::Gesture]<ep::gestures(book.type(route.part)));
                assert(route.part<3);
            }
        }
    }
    book.kind=ep::Cuero;
    for(int shape=0;shape<2;shape++)for(int angle:{0,22,90,155}){
        data[book.start(r)+ep::Shape]=shape+1;
        data[book.start(r)+ep::Rotation]=angle+1;
        for(int i=0;i<1000;i++){
            auto hit=cc.strike(book,r,0,rng);
            assert(ep::Profile::radius(hit[ep::X],hit[ep::Y])<=1);
            double a=angle*.017453292519943295,x=hit[ep::X]-64,y=hit[ep::Y]-16;
            double u=(x*std::cos(a)+y*std::sin(a))/10,v=(y*std::cos(a)-x*std::sin(a))/3;
            assert(std::max(std::abs(u),std::abs(v))<1.000001);
            if(!shape)assert(u*u+v*v<1.000001);
        }
    }
}
// A fake projected face gives deterministic pointer tests without a window.
void surfaceEditor(){
    using namespace pm::ui;
    namespace ep=pm::play;
    struct Brush final:theme::Brush{
        void fill(Rect,unsigned,int)override{}
        void line(int,int,int,int,unsigned,double)override{}
        int measure(const char*,Type)override{return 0;}
        void text(int,int,const char*,unsigned,Type)override{}
    } g;
    std::array<float,ep::Book::size(ep::Cuero)> data{};
    ep::Book b{ep::Cuero,32,3,data.data()};
    KeyEditor e;
    Entry input;
    e.choose(62,1);
    auto& guide=e.guide;
    const Rect view{10,20,128,128};
    auto write=[&](int i,float v){data.at(i-b.base)=v;};
    auto click=[&](int x,int y,bool right=false){return e.down(x,y,right,input,b,write);};
    auto project=[&]{
        e.project(g,view,b,[](ExecutionSurface& s,ep::Kind){
            // A small unplayable occluder and a second face at the right.
            const Vertex quad[]={{-64,-64,.5f,0},{64,-64,.5f,0},{-64,64,.5f,0},
                {64,64,.5f,0},{-64,64,.5f,0},{64,-64,.5f,0},
                {-64,64,.1f,0},{-32,64,.1f,0},{-64,32,.1f,0}};
            s.raster(quad,std::size(quad),[](Hit h)->ExecutionSurface::Point{
                if(h.first==6)return {};
                float x=h.first?127.5f-h.u*128:h.u*128-.5f;
                float y=h.first?127.5f-h.v*128:h.v*128-.5f;
                return {x,y,x>=100?2:0};
            });
        });
    };
    project();
    assert(guide.visible&&guide.part==1&&guide.anchorX==74&&guide.anchorY==131);
    assert(guide.at(11,21).face<0&&guide.at(74,131).face==0);
    assert(click(11,21)&&e.open()&&e.drag<0&&!b.route(62).assigned());
    assert(click(76,58,true)&&e.drag<0&&!b.route(62).assigned());
    assert(click(74,131)&&e.move(76,58,b,write));
    auto r=b.route(62);auto p=b.read(r);
    assert(r.part==1&&r.index==0&&p[ep::X]==66&&p[ep::Y]==89);
    auto saved=data;
    assert(e.move(1,1,b,write)&&e.move(11,21,b,write)&&e.move(122,50,b,write));
    assert(data==saved); // outside, covered, or across a seam
    project();
    assert(guide.anchorX==76&&guide.anchorY==58);
    auto inside=[&](int x,int y){return guide.pixels[(y-view.y)*128+x-view.x].inside;};
    assert(inside(85,58)&&!inside(85,56));
    e.change(b,ep::Shape,1,write);project();assert(inside(85,56));
    e.change(b,ep::Rotation,90,write);project();assert(!inside(85,56)&&inside(78,67));
    e.change(b,ep::SpreadX,0,write);e.change(b,ep::SpreadY,0,write);project();
    assert(guide.visible&&!inside(76,58));
    assert(click(122,50)&&b.read(r)[ep::Face]==2&&b.read(r)[ep::X]==112);
    saved=data;
    data[b.keyId(62)]=ep::Route{0,2}.code();
    assert(e.move(123,61,b,write)&&e.drag<0&&b.read(r)[ep::X]==112);
    data=saved;
    e.tab=1;
    assert(click(e.plot.cx(),e.plot.cy()));
    project();
    assert(!guide.visible); // the selected face has no samples here
    assert(!click(301,100)&&!e.open()&&guide.part<0);
}
int main() { surfaceEditor(); executionProfiles(); pointShapes(); performance(); gestures(); hands(); queue(); encoding(); impulses(); }
