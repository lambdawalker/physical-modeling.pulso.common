// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace pm::midi {

// Editor/offline only. Keep note mapping, microtiming and file paths in the
// instrument. Velocity zero releases a note, matching both existing exporters.
struct NoteEvent {
    int tick;
    int note;
    int velocity;
    int channel = 0;
};

// Preserve input order at equal ticks. A recorded control change can then
// precede its own note even in a file with simultaneous hits on other channels.
struct TrackEvent {
    enum Kind { note, control };
    int tick;
    Kind kind;
    int number;
    int value;
    int channel = 0;
};

using Bytes = std::vector<std::uint8_t>;

namespace detail {
inline void delta(Bytes& target, unsigned n) {
    for (int shift = 21; shift > 0; shift -= 7)
        if (n >> shift) target.push_back(0x80 | ((n >> shift) & 127));
    target.push_back(n & 127);
}

// Single-track SMF, 480 ticks per quarter. endTick is a minimum length so a
// recorded take can ring past the nominal pattern. Return empty on bad input.
template<class Event, class Convert>
Bytes encodeTrack(std::vector<Event>& events, double bpm, int endTick, Convert convert) {
    if (!std::isfinite(bpm) || bpm <= 0 || endTick < 0) return {};
    const double tempo = 60000000. / bpm;
    if (tempo < 1 || tempo >= 16777216.) return {};
    const auto us = static_cast<unsigned>(tempo);
    Bytes out = {'M','T','h','d', 0,0,0,6, 0,0, 0,1, 1,224,
                 'M','T','r','k', 0,0,0,0, 0,255,81,3,
                 std::uint8_t(us >> 16), std::uint8_t(us >> 8), std::uint8_t(us)};
    std::stable_sort(events.begin(), events.end(), [](const auto& a, const auto& b) {
        return a.tick < b.tick;
    });
    constexpr int maxDelta = 0x0fffffff;
    int prev = 0;
    for (const auto& item : events) {
        const TrackEvent e = convert(item);
        if (e.tick < 0 || e.tick - prev > maxDelta ||
            unsigned(e.channel) > 15 || unsigned(e.number) > 127 ||
            unsigned(e.value) > 127) return {};
        detail::delta(out, unsigned(e.tick - prev));
        out.push_back(std::uint8_t((e.kind == TrackEvent::control ? 0xb0 : 0x90) + e.channel));
        out.push_back(std::uint8_t(e.number));
        out.push_back(std::uint8_t(e.value));
        prev = e.tick;
    }
    if (endTick - prev > maxDelta) return {};
    detail::delta(out, unsigned(std::max(0, endTick - prev)));
    out.insert(out.end(), {255, 47, 0});
    const auto size = out.size() - 22;
    if (size > UINT32_MAX) return {};
    for (int i = 0; i < 4; ++i) out[21 - i] = std::uint8_t(size >> (8 * i));
    return out;
}

} // namespace detail

inline Bytes encodeTrack(std::vector<TrackEvent> events, double bpm, int endTick = 0) {
    return detail::encodeTrack(events, bpm, endTick, [](TrackEvent e) { return e; });
}

// Preserve the note-only API and avoid allocating a second event list.
inline Bytes encode(std::vector<NoteEvent> notes, double bpm, int endTick = 0) {
    return detail::encodeTrack(notes, bpm, endTick, [](NoteEvent e) {
        return TrackEvent{e.tick, TrackEvent::note, e.note, e.velocity, e.channel};
    });
}

} // namespace pm::midi
