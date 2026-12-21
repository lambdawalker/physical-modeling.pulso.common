// SPDX-License-Identifier: MIT
#include "pm/audio/outputs.hpp"
#include "pm/dsp/radial_modes.hpp"
#include "pm/dsp/resonators.hpp"
#include "pm/dsp/room.hpp"
#include "pm/dsp/variation.hpp"
#include "pm/ui/piano.hpp"
#include "pm/midi/file.hpp"
#include "pm/midi/order.hpp"
#include "pm/ui/geometry.hpp"
#include "pm/ui/painter.hpp"
#include "pm/ui/triangles.hpp"

#include <array>
#include <cassert>
#include <cstdio>
#include <memory>
#include <vector>

static_assert(sizeof(pm::dsp::modes) / sizeof(pm::dsp::Radial) == 16);

struct Event {
    unsigned frame, size;
    unsigned char data[3];
    unsigned id;
};

void ordering() {
    pm::midi::EventOrder<Event> order;
    assert(order.prepare(nullptr, 0) == nullptr);
    Event same[] = {{3, 3, {0x90, 36, 120}, 0}, {3, 3, {0xb2, 121, 0}, 1},
                    {3, 3, {0xb0, 1, 120}, 2}, {3, 2, {0xb0, 1}, 3},
                    {3, 3, {0xbf, 119, 32}, 4}, {0, 3, {0x90, 38, 99}, 5}};
    auto out = order.prepare(same, 6);
    unsigned expected[] = {5, 2, 4, 0, 1, 3};
    for (unsigned i = 0; i < 6; ++i) {
        assert(out[i].id == expected[i] && same[i].id == i);
    }
    std::array<Event, 513> events{};
    for (unsigned i = 0; i < events.size(); ++i) events[i].frame = 513 - i;
    assert(order.prepare(events.data(), 513) == events.data());
    out = order.prepare(events.data(), 512);
    assert(out[0].frame == 2 && out[511].frame == 513);
    std::reverse(events.begin(), events.end());
    assert(order.prepare(events.data(), 512) == events.data());
}

void files() {
    using namespace pm::midi;
    const Bytes expected = {'M','T','h','d',0,0,0,6,0,0,0,1,1,224,'M','T','r','k',0,0,0,26,
        0,255,81,3,7,161,32, 0,145,27,105, 0,144,38,92, 129,0,145,27,0, 129,156,32,255,47,0};
    assert(encode({{128,27,0,1},{0,27,105,1},{0,38,92}},120,20128) == expected);
    assert(encodeTrack({{128,TrackEvent::note,27,0,1},{0,TrackEvent::note,27,105,1},
                        {0,TrackEvent::note,38,92}},120,20128) == expected);
    auto mixed = encodeTrack({{6,TrackEvent::note,48,0,15},{0,TrackEvent::control,11,64,15},
                              {0,TrackEvent::note,48,117,15}},120);
    const Bytes payload = {0,191,11,64, 0,159,48,117, 6,159,48,0, 0,255,47,0};
    assert(mixed.size() == 29 + payload.size());
    assert(std::equal(payload.begin(), payload.end(), mixed.begin() + 29));
    assert(encodeTrack({{0,TrackEvent::control,128,0}},120).empty());
    assert(encodeTrack({{0,TrackEvent::control,3,-1}},120).empty());
    assert(encode({}, 0).empty() && encode({}, NAN).empty());
    assert(encode({{-1,60,120}}, 96).empty());
    assert(encode({{0,128,120}}, 96).empty());
    assert(encode({{0,60,-1}}, 96).empty());
    assert(encode({{0,60,127,16}}, 96).empty());
    assert(encode({}, 96, 0x10000000).empty());
    auto big = encode(std::vector<NoteEvent>(17000, {0,36,100}), 120);
    assert(big.size() == 22+7+4*17000+4 && big[19] == 1);
}

template<class Layout>
void routing() {
    std::array<std::array<float, 3>, Layout::channels> memory{};
    std::array<float*, Layout::channels> p{};
    for (unsigned i = 0; i < p.size(); ++i) {
        p[i] = memory[i].data();
        memory[i].fill(-1);
    }
    typename Layout::Block block{p};
    assert(block.clear(2));
    for (unsigned slot = 0; slot < Layout::voices; ++slot) {
        auto pair = block.voice(slot);
        *pair.left = *pair.right = float(slot+1);
    }
    assert(!block.voice(Layout::voices).left);
    *block.wet().left = *block.wet().right = 99;
    for (unsigned i = 0; i < p.size(); ++i) {
        int expected = i/2 == Layout::room ? 99 : int(i/2 + (i/2 < Layout::room));
        assert(p[i][0] == expected && p[i][1] == 0 && p[i][2] == -1);
    }
    auto saved = p[0][0];
    p.back() = nullptr;
    assert(!block.clear(2) && p[0][0] == saved);
}

void audio() {
    using namespace pm::dsp;
    ContactBand contact;
    contact.start(48000, .9, .7, .1);
    auto copy = contact;
    for (int i = 0; i < 3000; ++i) assert(copy.tick() == contact.tick());
    assert(contact.tick() == 0);
    for (double rate : {22050., 48000., 96000., 192000.}) {
        MembraneMode mode;
        mode.x = 1;
        mode.tune(210, .5, rate);
        for (int i = 0; i < rate/2; ++i) mode.tick(0, 0);
        assert(std::abs(std::hypot(mode.x,mode.y) - .001) < 1e-8);
        BoundedMembraneMode high;
        high.x = high.y = 1;
        high.tune(rate/2, 1, rate, 5);
        assert(high.tick(.4,.7) == 0);
        auto room = std::make_unique<Room>();
        room->setup(rate, 1);
        double l = 3, r = 3, energy = 0;
        room->tick(0,l,r,rate);
        assert(l == 0 && r == 0);
        for (int i = 0; i < 4*rate+1; ++i) {
            room->tick(i == 0 ? 1 : 0, l, r, rate);
            energy += l*l + r*r;
        }
        assert(energy > .01 && std::isfinite(energy) && l == 0 && r == 0);
    }
}

void editor() {
    using namespace pm::ui;
    struct Backend final : Painter<Palette{1,2,3,4,5,6}> {
        unsigned color = 0;
        void fill(Rect, unsigned c, int) override { color = c; }
        void line(int,int,int,int,unsigned,double) override {}
        int measure(const char*, Type) override { return 10; }
        void text(int x, int y, const char*, unsigned c, Type) override {
            assert(x == 15 && y == 21 && c == 4);
        }
    } painter;
    constexpr Rect box{5,7,30,20};
    painter.button(box, "On", true);
    assert(painter.color == 6);
    painter.track({0,40}, 12, 22, 7);
    assert(painter.color == 7);
    static_assert(box.contains(5,7) && !box.contains(35,7) && box.inset(4).w == 22);
    Canvas<> view{1400, 800};
    assert(view.localX(139) == -1 && view.localX(140) == 0 && view.localY(60) == 60);
    Canvas<> hidden{0,0};
    assert(hidden.localX(0) == -1);
    Track t{20,60};
    assert(t.pixel(.5) == 40 && t.fraction(45) == .625 && t.fraction(-5) == 0);
    struct Mesh {
        std::vector<Vertex> triangles;
        int articulation(std::size_t i) const { return int(i/3); }
    } mesh{{{0,0,.5f,0},{1,0,.5f,0},{0,1,.5f,0},
            {0,0,.3f,0},{0,1,.3f,0},{1,0,.3f,0},
            {0,0,.1f,0},{0,0,.1f,0},{0,0,.1f,0}}};
    assert(pick(mesh, .2f, .2f) == 1 && pick(mesh, 1, 1) == -1);
}

void piano() {
    using namespace pm::ui;
    for(int i=0;i<7;++i){
        auto base=playDial(i),depth=playDial(i,true);
        int x=base.knob.cx(),y=base.knob.cy();
        assert(base.contains(x,y)&&!depth.contains(x,y));
        assert(depth.contains(x+21,y)&&!base.contains(x+21,y));
        {
            DialModifiers shift(true);
            assert(!base.contains(x,y)&&depth.contains(x,y));
            // Shift redirects the drag only, never the value or CC readouts.
            assert(base.contains(base.value.cx(),base.value.cy()));
            assert(base.contains(base.cc.cx(),base.cc.cy()));
            {DialModifiers plain(false);assert(base.contains(x,y)&&!depth.contains(x,y));}
            assert(depth.contains(x,y));
        }
        assert(base.contains(x,y)&&!depth.contains(x,y));
        for(int dx=-26;dx<=26;++dx) for(int dy=-45;dy<=45;++dy)
            assert(!base.contains(x+dx,y+dy)||!depth.contains(x+dx,y+dy));
    }
    RackPiano conga(30,84,3,12,0),bongo(30,36,2,12,0),bell(54,65,4,5,0);
    assert(conga.limit&&bongo.limit&&bell.limit);
    assert(bongo.action(72)<0&&bongo.action(71)==35&&bell.action(54)==65);
    for(int i=0;i<53;++i){
        auto r=conga.keys[i].rect;
        for(auto p:{&bongo,&bell}){
            auto k=p->keys[i].rect;
            assert(k.x==r.x&&k.y==r.y&&k.w==r.w&&k.h==r.h);
            assert(p->indexAt(k.cx(),k.y+k.h-8)==i);
        }
    }
    PairPiano pair;
    for(int n=0;n<128;++n){
        pair.shift=pair.keyboard().reveal(n,n);
        auto r=pair.keyboard().keys[n].rect;
        int x=r.cx(),y=r.y+r.h-7;
        auto cap=pair.keyboard().configure(n);
        assert(pair.keyboard().configAt(cap.cx(),cap.cy())==n);
        assert(pair.keyboard().indexAt(cap.cx(),cap.cy())==-1);
        assert(pair.keyboard().black(n)?r.w==20:r.w>=25&&r.w<=26);
        assert(pair.beginPiano(x,y)&&pair.endPiano(x,y)==n);
    }
    assert(pair.shift==pair.keyboard().limit);
    auto t=pair.keyboard().thumb();
    assert(pair.beginPiano(t.cx(),t.cy())&&pair.endPiano(0,t.cy())<0&&pair.shift==0);
    assert(pair.beginPiano(600,680)&&pair.endPiano(500,680)<0&&pair.shift==100);
    assert(pair.beginPiano(600,680));
    pair.cancelPiano();
    assert(pair.endPiano(600,680)<0);
    pair.select(1,36);
    auto s=dockArrow(0);
    assert(pair.stepStroke(s.cx(),s.cy())&&pair.padIndex()==15);
}

void controls() {
    using namespace pm::ui;
    using pm::dsp::varied;
    static_assert(varied(60,0,100,25,-1)==35 && varied(60,0,100,25,1)==85);
    static_assert(varied(95,0,100,25,-1)==70 && varied(95,0,100,25,1)==100);
    static_assert(varied(2,0,100,25,0)==13.5 && varied(60,0,100,0,1)==60);
    static_assert(varied(-6,-48,6,100,-1)==-48 && varied(-6,-48,6,100,1)==6);
    static_assert(varied(-6,-48,6,25,-1)==-19.5);
    static_assert(editorKey(104,103,104,113,114,115)=='1');
    Entry e;
    float value=0;
    int cc=-1;
    auto key=[&](unsigned c){
        return e.key(c,[&](int id,float v){assert(id==7);value=v;},
                       [&](int id,int code){assert(id==9);cc=code;});
    };
    assert(!key('Q'));
    e.begin(7,Entry::Value,{"dB",1});
    for(unsigned c:{45,54,44,55,8,53,13})assert(key(c));
    assert(value==-6.5f && !e.active());
    e.begin(7,Entry::Value,{"Hz",1,200,true});
    key('4');key('0');key('0');key(13);
    assert(value==12);
    e.begin(7,Entry::Value);
    key('0');key(27);
    assert(value==12 && !e.active());
    e.begin(9,Entry::Controller);
    key('1');key('2');key('0');key(13);
    assert(e.invalid && e.active() && cc==-1);
    key(8);key(8);key('1');key('9');key(13);
    assert(!e.active() && cc==119);
    e.begin(9,Entry::Controller);key(127);
    assert(!e.active() && cc==-1);
    Slots slots{{20,10,658,46},13,6};
    slots.reveal(12);
    assert(slots.first==7 && slots.hit(slots.cell(12).cx(),30)==12);
    assert(slots.hit(25,30)==-2 && slots.first==6);
    assert(!slots.scroll(45,80,1) && slots.first==6);
    slots.reveal(0);
    assert(slots.first==0 && slots.hit(slots.cell(0).cx(),30)==0);
}

int main() {
    using namespace pm::audio;
    routing<Outputs<13,4>>();
    routing<Outputs<7>>();
    routing<Outputs<3>>();
    float* eight[8]{};
    Outputs<7>::Block mismatch{eight};
    assert(!mismatch.clear(64) && !mismatch.wet().left);
    ordering();
    files();
    audio();
    editor();
    controls();
    piano();
    std::puts("Core MIDI, DSP, output routing and editor checks passed");
}
