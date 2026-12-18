// SPDX-License-Identifier: MIT
// Minimal consumer. No plug-in entry point, SDK, audio device or GUI required.
#include "pm/audio/outputs.hpp"
#include "pm/midi/order.hpp"
#include "pm/midi/file.hpp"
#include "pm/ui/painter.hpp"
#include <cassert>

namespace instrument {
using Layout = pm::audio::Outputs<13, 4>; // Room on the fifth stereo pair.
static_assert(Layout::channels == 28 && Layout::pair(4) == 5);
using Canvas = pm::ui::Canvas<1120, 800>;
constexpr pm::ui::Palette panel{0x0c0e11, 0x282a2c, 0x3e3a36, 0x132023, 0xededf1, 0x46dfca};
using Painter = pm::ui::Painter<panel>;

struct Event {
    unsigned frame, size;
    unsigned char data[3];
};

struct Processor {
    pm::midi::EventOrder<Event> midi;
    // This adapter only demonstrates MIDI priority and output addressing.
    // A real instrument supplies its own synthesis and channel mapping.
    bool process(std::span<float* const> outputs, unsigned frames, const Event* input, unsigned n) {
        Layout::Block block{outputs};
        if (!block.clear(frames)) return false;
        const auto* ordered = midi.prepare(input, n);
        auto voice = block.voice(4);
        float level = 1.f;
        for (unsigned i = 0; i < n; ++i) {
            const Event& e = ordered[i];
            if (e.size < 3 || e.frame >= frames) continue;
            if (e.data[0] == 0xb0 && e.data[1] == 7) level = e.data[2]/127.f;
            if (e.data[0] == 0x90 && e.data[2]) {
                voice.left[e.frame] = voice.right[e.frame] = level * e.data[2]/127.f;
            }
        }
        return true;
    }
};
} // namespace instrument

int main() {
    using namespace instrument;
    float audio[Layout::channels][16]{};
    float* out[Layout::channels];
    for (unsigned i = 0; i < Layout::channels; ++i) out[i] = audio[i];
    Event in[] = {{8,3,{0x90,36,127}}, {8,3,{0xb0,7,64}}};
    Processor processor;
    assert(processor.process(out,16,in,2));
    assert(audio[10][8] == 64.f/127 && audio[11][8] == audio[10][8]);
    assert(audio[8][8] == 0 && audio[9][8] == 0);

    // Export is separate from the audio callback.
    const auto bytes = pm::midi::encode({{0,36,127}, {48,36,0}}, 98, 3840);
    assert(!bytes.empty());
}
