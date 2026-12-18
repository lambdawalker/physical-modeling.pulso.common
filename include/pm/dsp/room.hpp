// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>

namespace pm::dsp {

// Four-line room from the hand-drum engine. Store one instance per processor.
// setup changes tap times and reflection without clearing an existing tail.
class Room {
    static constexpr unsigned length = 16384;
    float lines_[4][length]{}, filter_[4]{};
    unsigned cursor_ = 0;
    int tap_[4]{}, remaining_ = 0;
    float reflect_ = 0;

public:
    void setup(double rate, int room) noexcept {
        constexpr double delays[] = {.0197, .0263, .0329, .0413};
        room = std::clamp(room, 0, 2);
        for (int i = 0; i < 4; ++i)
            tap_[i] = std::clamp(int(rate * delays[i] * (.66 + .48*room)), 1, int(length-1));
        reflect_ = .32f + .186f*room;
    }

    void tick(float input, double& left, double& right, double rate) noexcept {
        if (std::abs(input) > 1e-8) remaining_ = int(4*rate);
        if (!remaining_) {
            left = right = 0;
            return;
        }
        --remaining_;
        float sum = 0;
        for (int i = 0; i < 4; ++i) {
            const auto read = (cursor_ - tap_[i]) & (length-1);
            filter_[i] += .6f * (lines_[i][read] - filter_[i]);
            sum += filter_[i];
        }
        for (int i = 0; i < 4; ++i) {
            const float x = input * (i == 1 ? -.63f : .68f) + reflect_ * (sum*.5f - filter_[i]);
            lines_[i][cursor_] = std::abs(x) < 1e-12f ? 0 : x;
        }
        cursor_ = (cursor_ + 1) & (length-1);
        left = filter_[0] + .64*filter_[1];
        right = filter_[2] - .64*filter_[3];
    }
};

} // namespace pm::dsp
