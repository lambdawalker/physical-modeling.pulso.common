// SPDX-License-Identifier: MIT
// Only tests/compare.py supplies the extracted, instrument-local declarations.
#include "pm/dsp/resonators.hpp"
#include "pm/dsp/room.hpp"
#include "pm/midi/order.hpp"
#include "pm/ui/geometry.hpp"
#include <array>
#include <cassert>
#include <memory>
#include <random>

namespace original {
#include "original.inc"
}

void compareOrder() {
    struct Event {
        unsigned frame, size;
        unsigned char data[3];
        unsigned sequence;
    };
    std::array<Event, 513> messages{};
    original::MidiOrder<Event> before;
    pm::midi::EventOrder<Event> after;
    std::mt19937 rng(741);
    for (unsigned count : {0u, 1u, 2u, 16u, 113u, 512u, 513u}) {
        for (unsigned i = 0; i < count; ++i) {
            auto& event = messages[i];
            event.frame = rng()%31;
            event.size = 1 + rng()%3;
            event.data[0] = (rng()%2 ? 0xb0 : 0x90) + rng()%16;
            event.data[1] = rng()%128;
            event.sequence = i;
        }
        auto a = before.prepare(messages.data(),count);
        auto b = after.prepare(messages.data(),count);
        for (unsigned i = 0; i < count; ++i) assert(a[i].sequence == b[i].sequence);
    }
}

void compareGeometry() {
    for (int w : {840,1120,1400,1547}) for (int h : {600,800,900,1000}) {
        original::Canvas a{w,h};
        pm::ui::Canvas<> b{w,h};
        assert(a.scale() == b.scale() && a.x() == b.x() && a.y() == b.y());
        for (int i = -5; i <= w; ++i) {
            assert(a.localX(i+.4) == b.localX(i+.4));
            assert(a.localY(i+.8) == b.localY(i+.8));
        }
    }
    original::Track a{44,248};
    pm::ui::Track b{44,248};
    for (int i = 0; i < 300; ++i) {
        assert(a.fraction(i) == b.fraction(i));
        assert(a.pixel(i*.004) == b.pixel(i*.004));
    }
}

void compareDsp(double rate) {
#ifdef REF_CONTACT
    original::ContactBand a;
    pm::dsp::ContactBand b;
    a.start(rate,.72,.83,.21);
    b.start(rate,.72,.83,.21);
    for (int i = 0; i < int(rate*.05); ++i) assert(a.tick() == b.tick());
#else
    original::Mode a;
#ifdef REF_BOUNDED
    pm::dsp::BoundedMembraneMode b;
#else
    pm::dsp::MembraneMode b;
#endif
    for (double frequency : {180., 455., .43*rate, .49*rate}) {
        a.x = b.x = .73;
        a.y = b.y = -.12;
#ifdef REF_BOUNDED
        a.tune(frequency, .6, rate, 120);
        b.tune(frequency, .6, rate, 120);
#else
        a.tune(frequency, .6, rate);
        b.tune(frequency, .6, rate);
        a.sensitivity = b.sensitivity = 120/rate;
#endif
        for (int i = 0; i < 4096; ++i) {
            double bend = .19 * std::exp(-i/1000.);
            assert(a.tick(.25, bend) == b.tick(.25, bend) && a.y == b.y);
        }
    }
    for (int space = 0; space < 3; ++space) {
        auto roomA = std::make_unique<original::Space>();
        auto roomB = std::make_unique<pm::dsp::Room>();
        roomA->setup(rate,space);
        roomB->setup(rate,space);
        for (int i = 0; i < int(rate/2); ++i) {
            double l1=0, r1=0, l2=0, r2=0;
            const float x = i%12371 == 0 ? .7f : 0;
            roomA->tick(x,l1,r1,rate);
            roomB->tick(x,l2,r2,rate);
            assert(l1 == l2 && r1 == r2);
        }
    }
#endif
}

int main() {
    compareOrder();
    compareGeometry();
    for (double rate : {22050., 44100., 48000., 96000., 192000.}) compareDsp(rate);
}
