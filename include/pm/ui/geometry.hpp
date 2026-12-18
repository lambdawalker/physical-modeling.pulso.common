// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>

namespace pm::ui {

// A logical editor centered in a physical window. Use the same transform for
// rendering and pointer events, including the letterbox at non-native ratios.
template<int Width = 1120, int Height = 800>
struct Canvas {
    static_assert(Width > 0 && Height > 0);
    static constexpr int width = Width, height = Height;
    int w, h;

    double scale() const noexcept {
        return std::max(0., std::min(double(w) / width, double(h) / height));
    }
    int x() const noexcept { return (w - int(std::lround(width * scale()))) / 2; }
    int y() const noexcept { return (h - int(std::lround(height * scale()))) / 2; }
    int localX(double px) const noexcept {
        return scale() > 0 ? int(std::floor((px - x()) / scale())) : -1;
    }
    int localY(double py) const noexcept {
        return scale() > 0 ? int(std::floor((py - y()) / scale())) : -1;
    }
};

struct Rect {
    int x, y, w, h;
    constexpr bool contains(int px, int py) const noexcept {
        return px >= x && px < x + w && py >= y && py < y + h;
    }
    constexpr int cx() const noexcept { return x + w / 2; }
    constexpr int cy() const noexcept { return y + h / 2; }
    constexpr Rect inset(int d) const noexcept { return {x + d, y + d, w - 2*d, h - 2*d}; }
};

struct Track {
    int left, right;
    int pixel(double fraction) const noexcept {
        return left + int(std::lround((right - left) * std::clamp(fraction, 0., 1.)));
    }
    double fraction(int x) const noexcept {
        return left == right ? 0. : std::clamp(double(x - left) / (right - left), 0., 1.);
    }
};

} // namespace pm::ui
