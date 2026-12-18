// SPDX-License-Identifier: MIT
#include "pm/audio/outputs.hpp"
#include "pm/dsp/radial_modes.hpp"
#include "pm/dsp/resonators.hpp"
#include "pm/dsp/room.hpp"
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
    std::puts("Core MIDI, DSP, output routing and editor checks passed");
}
