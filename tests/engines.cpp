// SPDX-License-Identifier: MIT
#include <pm/audio/event_queue.hpp>
#include <pm/engines/strike/surface.hpp>
#include <pm/engines/strike/excitation.hpp>
#include <cassert>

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
int main() { queue(); encoding(); impulses(); }
